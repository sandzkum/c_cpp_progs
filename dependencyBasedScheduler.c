#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_JOBS 100
#define MAX_DEPENDENCIES 10

typedef struct JobException {
    int code;
    char message[128];
} JobException;

typedef struct Job {
    char jobId[16];
    int numDependencies;
    struct Job *dependencies[MAX_DEPENDENCIES];
    int completed;   // 0 not done, 1 success, -1 failure
    void (*doWork)(struct Job*, JobException*); // function pointer for job work
} Job;

typedef struct {
    Job *jobs[MAX_JOBS];
    int numJobs;
    int numRunning;
    int failFlag; // 1 if failure happened
    pthread_mutex_t lock;
    pthread_cond_t cond;
} PipelineManager;

void failJob(Job *job, JobException *ex) {
    printf("Job %s failed: %s\n", job->jobId, ex->message);
}

void sampleWork(Job *job, JobException *ex) {
    printf("Job %s started work\n", job->jobId);
    sleep(1);
    if (strcmp(job->jobId, "F") == 0) { // example failure in job F
        ex->code = 1;
        snprintf(ex->message, sizeof(ex->message), "Simulated failure in job %s", job->jobId);
        return;
    }
    ex->code = 0; // success
    printf("Job %s completed work\n", job->jobId);
}

// Count unfinished dependencies
int unfinishedDependencies(Job *job) {
    int count = 0;
    for (int i = 0; i < job->numDependencies; i++) {
        if (job->dependencies[i]->completed != 1) {
            count++;
        }
    }
    return count;
}

void* workerThread(void* arg);

void execute(PipelineManager *pm);

Job* findJobById(PipelineManager* pm, const char* jobId) {
    for (int i=0; i < pm->numJobs; i++) {
        if (strcmp(pm->jobs[i]->jobId, jobId) == 0)
            return pm->jobs[i];
    }
    return NULL;
}

PipelineManager* createPipelineManager() {
    PipelineManager* pm = malloc(sizeof(PipelineManager));
    pm->numJobs = 0;
    pm->numRunning = 0;
    pm->failFlag = 0;
    pthread_mutex_init(&pm->lock, NULL);
    pthread_cond_init(&pm->cond, NULL);
    return pm;
}

void addJob(PipelineManager *pm, Job *job) {
    if(pm->numJobs < MAX_JOBS) {
        pm->jobs[pm->numJobs++] = job;
    }
}

typedef struct {
    PipelineManager *pm;
    Job *job;
} ThreadArg;

void* workerThread(void* arg) {
    ThreadArg *targ = (ThreadArg*)arg;
    PipelineManager *pm = targ->pm;
    Job *job = targ->job;
    free(targ);

    JobException ex;
    job->doWork(job, &ex);

    pthread_mutex_lock(&pm->lock);
    if (ex.code == 0) {
        job->completed = 1;
    } else {
        job->completed = -1;
        pm->failFlag = 1;
        failJob(job, &ex);
    }
    pm->numRunning--;
    pthread_cond_signal(&pm->cond);
    pthread_mutex_unlock(&pm->lock);
    return NULL;
}

// Execute jobs in dependency order with concurrency
void execute(PipelineManager *pm) {
    pthread_t threads[MAX_JOBS];

    while (1) {
        pthread_mutex_lock(&pm->lock);

        // If failure happened, wait any running threads, then break and terminate
        if (pm->failFlag) {
            while (pm->numRunning > 0) {
                pthread_cond_wait(&pm->cond, &pm->lock);
            }
            pthread_mutex_unlock(&pm->lock);
            printf("Pipeline terminated due to job failure.\n");
            return;
        }

        // Collect jobs ready to run
        int readyCount = 0;
        Job* readyJobs[MAX_JOBS];
        for (int i = 0; i < pm->numJobs; i++) {
            Job *job = pm->jobs[i];
            if (job->completed == 0 && unfinishedDependencies(job) == 0) {
                readyJobs[readyCount++] = job;
            }
        }

        // If no jobs running and no ready jobs, either success or done
        if (readyCount == 0) {
            if (pm->numRunning == 0) {
                // All jobs completed successfully or no runnable jobs left
                // Check if all succeeded
                int allSuccess = 1;
                for (int i = 0; i < pm->numJobs; i++) {
                    if (pm->jobs[i]->completed != 1) {
                        allSuccess = 0;
                        break;
                    }
                }
                pthread_mutex_unlock(&pm->lock);
                if (allSuccess) {
                    printf("Pipeline completed successfully.\n");
                } else {
                    printf("Pipeline incomplete or has failed jobs.\n");
                }
                return;
            }
            // Wait for running jobs to complete
            pthread_cond_wait(&pm->cond, &pm->lock);
            pthread_mutex_unlock(&pm->lock);
            continue;
        }

        // Start all ready jobs in separate threads
        for (int i = 0; i < readyCount; i++) {
            if (pm->failFlag) break;
            ThreadArg *targ = malloc(sizeof(ThreadArg));
            targ->pm = pm;
            targ->job = readyJobs[i];
            pm->numRunning++;
            pthread_create(&threads[pm->numRunning-1], NULL, workerThread, targ);
        }

        pthread_mutex_unlock(&pm->lock);
    }
}

int main() {
    PipelineManager *pm = createPipelineManager();

    // Create jobs
    Job A = {.jobId="A", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job B = {.jobId="B", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job C = {.jobId="C", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job E = {.jobId="E", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job F = {.jobId="F", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job G = {.jobId="G", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job K = {.jobId="K", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job L = {.jobId="L", .numDependencies=0, .completed=0, .doWork=sampleWork};
    Job M = {.jobId="M", .numDependencies=0, .completed=0, .doWork=sampleWork};

    // Add dependencies according to example graph:
    // A --> B --> C ------
    //  |                  |  
    //  |                   --> G  
    //  ---> E --> F--------^  
    // K --> L --> M  

    B.numDependencies = 1; B.dependencies[0] = &A;
    C.numDependencies = 2; C.dependencies[0] = &B; C.dependencies[1] = &F;
    E.numDependencies = 1; E.dependencies[0] = &A;
    F.numDependencies = 1; F.dependencies[0] = &E;
    G.numDependencies = 3; G.dependencies[0] = &C; G.dependencies[1] = &F; G.dependencies[2] = NULL; // Ignore last if null
    K.numDependencies = 0;
    L.numDependencies = 1; L.dependencies[0] = &K;
    M.numDependencies = 1; M.dependencies[0] = &L;

    // Add jobs to pipeline manager
    addJob(pm, &A);
    addJob(pm, &B);
    addJob(pm, &C);
    addJob(pm, &E);
    addJob(pm, &F);
    addJob(pm, &G);
    addJob(pm, &K);
    addJob(pm, &L);
    addJob(pm, &M);

    // Execute pipeline
    execute(pm);

    pthread_mutex_destroy(&pm->lock);
    pthread_cond_destroy(&pm->cond);
    free(pm);

    return 0;
}

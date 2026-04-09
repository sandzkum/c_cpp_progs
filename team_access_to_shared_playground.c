//https://enginebogie.com/public/question/team-access-to-shared-playground/1554?srsltid=AfmBOoossgnz-uDtvAQtICQc8GrWCdhnu5QBWLBvyJ3q_JRn3w_qD-LE


#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_PLAYERS 10
#define MAX_TEAMS 100  // max number of teams in queue

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t cond;

    int team_in_playground;      // current team inside, -1 means none
    int players_inside;          // number of players inside
    int waiting_teams[MAX_TEAMS]; // queue of team IDs waiting to access
    int queue_head;
    int queue_tail;
} Playground;

Playground playground;

void queue_push(int team_id) {
    int next_tail = (playground.queue_tail + 1) % MAX_TEAMS;
    if (next_tail == playground.queue_head) {
        // Queue full - should not happen if used properly
        fprintf(stderr, "Waiting teams queue overflow\n");
        exit(1);
    }
    playground.waiting_teams[playground.queue_tail] = team_id;
    playground.queue_tail = next_tail;
}

int queue_pop() {
    if (playground.queue_head == playground.queue_tail)
        return -1; // empty
    int team_id = playground.waiting_teams[playground.queue_head];
    playground.queue_head = (playground.queue_head + 1) % MAX_TEAMS;
    return team_id;
}

int queue_front() {
    if (playground.queue_head == playground.queue_tail)
        return -1; // empty
    return playground.waiting_teams[playground.queue_head];
}

int queue_contains(int team_id) {
    int i = playground.queue_head;
    while (i != playground.queue_tail) {
        if (playground.waiting_teams[i] == team_id)
            return 1;
        i = (i + 1) % MAX_TEAMS;
    }
    return 0;
}

void enter_playground(int team_id) {
    pthread_mutex_lock(&playground.lock);

    // If team is not in queue and not currently inside, add to queue
    if (playground.team_in_playground != team_id && !queue_contains(team_id)) {
        queue_push(team_id);
        printf("Team %d added to waiting queue\n", team_id);
    }
    
    // Wait conditions:
    // 1) Either playground is free or occupied by same team
    // 2) Capacity not exceeded
    // 3) It is this team's turn (head of queue)
    while ((playground.team_in_playground != -1 && playground.team_in_playground != team_id)
       || (playground.players_inside >= MAX_PLAYERS)
       || ((queue_front() != team_id) )) {    //&& (playground.team_in_playground != team_id)
    pthread_cond_wait(&playground.cond, &playground.lock);
}

    // Allowed to enter
    playground.team_in_playground = team_id;
    playground.players_inside++;
    
    // If first player of this team, remove team from queue
    if (playground.players_inside == MAX_PLAYERS) {
        int popped = queue_pop();
        if (popped != team_id) {
            fprintf(stderr, "Logic error: popped team %d differs from entering team %d\n", popped, team_id);
            exit(1);
        }
    }

    printf("Player from team %d entered playground (inside now: %d)\n",
           team_id, playground.players_inside);

    pthread_mutex_unlock(&playground.lock);
}

void exit_playground(int team_id) {
    pthread_mutex_lock(&playground.lock);

    playground.players_inside--;
    printf("Player from team %d left playground (inside now: %d)\n",
           team_id, playground.players_inside);

    if (playground.players_inside == 0) {
        // Playground empty now
        playground.team_in_playground = -1;
        pthread_cond_broadcast(&playground.cond);
        printf("Playground is now empty\n");
    } else {
        // Signal others in case of capacity slots freed
        pthread_cond_broadcast(&playground.cond);
    }

    pthread_mutex_unlock(&playground.lock);
}

// Simulation of player thread behavior
typedef struct {
    int team_id;
    int player_id;
} PlayerArgs;

void* player_thread(void* arg) {
    PlayerArgs* p = (PlayerArgs*) arg;

    enter_playground(p->team_id);

    // Simulate playing inside the playground
    usleep(100000 + (rand() % 100000)); // 100-200 ms

    exit_playground(p->team_id);

    return NULL;
}

int main() {
    pthread_mutex_init(&playground.lock, NULL);
    pthread_cond_init(&playground.cond, NULL);
    playground.team_in_playground = -1;
    playground.players_inside = 0;
    playground.queue_head = 0;
    playground.queue_tail = 0;

    const int total_players = 30;
    pthread_t threads[total_players];
    PlayerArgs args[total_players];

    // Simulate players from 3 teams arriving concurrently
    for (int i = 0; i < total_players; i++) {
        args[i].team_id = (i % 3) + 1; // Teams 1,2,3 cyclically
        args[i].player_id = i;
        pthread_create(&threads[i], NULL, player_thread, &args[i]);
        usleep(30000); // stagger arrivals slightly
    }

    for (int i = 0; i < total_players; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&playground.lock);
    pthread_cond_destroy(&playground.cond);

    return 0;
}

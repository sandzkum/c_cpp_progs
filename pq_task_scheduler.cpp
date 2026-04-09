#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <chrono>
#include <atomic>
#include <memory>

struct Task {
    std::string name;
    int priority;
    
    Task(const std::string& n, int p) : name(n), priority(p) {}
    
    // Required for std::priority_queue comparison
    bool operator<(const Task& other) const {
        return priority > other.priority;  // Min-heap: lower priority # = higher priority
    }
};

class PriorityQueue {
private:
    std::priority_queue<Task> tasks;
    std::mutex mutex;
    std::condition_variable cond;
    std::atomic<bool> stopped{false};

public:
    void push(const Task& task) {
        std::lock_guard<std::mutex> lock(mutex);
        if (tasks.size() >= 100) {  // MAX_TASKS limit
            return;
        }
        tasks.push(task);
        cond.notify_one();
    }
    
    bool pop(Task& task) {
        std::unique_lock<std::mutex> lock(mutex);
        
        cond.wait(lock, [this] { 
            return !tasks.empty() || stopped.load(); 
        });
        
        if (stopped.load() && tasks.empty()) {
            return false;
        }
        
        task = tasks.top();
        tasks.pop();
        return true;
    }
    
    void stop() {
        stopped.store(true);
        cond.notify_all();
    }
    
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex);
        return tasks.empty();
    }
};

class TaskScheduler {
private:
    size_t n_workers;
    std::vector<std::thread> workers;
    PriorityQueue pq;
    std::atomic<bool> running{false};

public:
    TaskScheduler(size_t num_workers) : n_workers(num_workers) {}
    
    ~TaskScheduler() {
        stop();
        join_all();
    }
    
    void addTask(const std::string& name, int priority) {
        pq.push(Task(name, priority));
    }
    
    void start() {
        if (running.load()) return;
        
        running.store(true);
        workers.reserve(n_workers);
        
        for (size_t i = 0; i < n_workers; ++i) {
            workers.emplace_back([this] { worker_func(); });
        }
    }
    
    void stop() {
        running.store(false);
        pq.stop();
    }
    
    void join_all() {
        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
    
private:
    void worker_func() {
        while (running.load()) {
            Task task;
            if (pq.pop(task)) {
                std::cout << "Executing " << task.name 
                         << " (priority: " << task.priority << ")\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            } else {
                break;
            }
        }
    }
};

int main() {
    TaskScheduler scheduler(3);
    
    std::cout << "Adding tasks...\n";
    scheduler.addTask("Task A", 2);
    scheduler.addTask("Task B", 1);  // High priority
    scheduler.addTask("Task C", 3);  // Low priority  
    scheduler.addTask("Task D", 2);
    scheduler.addTask("Task E", 1);  // High priority
    
    std::cout << "Starting scheduler...\n";
    scheduler.start();
    
    // Scheduler automatically stops and cleans up via destructor
    std::cout << "Scheduler completed.\n";
    
    return 0;
}

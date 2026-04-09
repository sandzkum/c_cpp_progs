#include <unordered_map>
#include <string>
#include <memory>
#include <shared_mutex>
#include <atomic>
#include <optional>
#include <array>
#include <mutex>

class ShardedConcurrentLRUCache {
private:
    static constexpr size_t NUM_SHARDS = 16;
    std::array<std::shared_mutex, NUM_SHARDS> shard_locks_;  // Changed to shared_mutex
    
    size_t shard_index(const std::string& key) const {
        return std::hash<std::string>{}(key) % NUM_SHARDS;
    }
    
    std::array<std::unordered_map<std::string, Node*>, NUM_SHARDS> shards_;
    std::atomic<size_t> cur_size_{0};
    size_t max_size_;
    
    struct Node {
        std::string key, value;
        Node* prev, *next;
        Node(std::string k, std::string v) : key(std::move(k)), value(std::move(v)), 
                                           prev(nullptr), next(nullptr) {}
    };
    
    Node* head_ = new Node("", "");
    Node* tail_ = new Node("", "");
    mutable std::shared_mutex list_lock_;  // Global list protection

public:
    ShardedConcurrentLRUCache(size_t max_size) : max_size_(max_size) {
        head_->next = tail_;
        tail_->prev = head_;
    }
    
    std::optional<std::string> get(const std::string& key) {
        size_t shard = shard_index(key);
        std::shared_lock read_lock(shard_locks_[shard]);  // Reader lock
        
        auto& shard_map = shards_[shard];
        auto it = shard_map.find(key);
        if (it == shard_map.end()) return std::nullopt;
        
        touch_node(it->second);
        return it->second->value;
    }
    
    void put(std::string key, std::string value) {
        size_t shard = shard_index(key);
        std::unique_lock write_lock(shard_locks_[shard]);  // Writer lock
        
        auto& shard_map = shards_[shard];
        auto map_it = shard_map.find(key);
        if (map_it != shard_map.end()) {
            map_it->second->value = std::move(value);
            touch_node(map_it->second);
            return;
        }
        
        if (cur_size_.fetch_add(1) > max_size_) {
            evict_lru();
            cur_size_.fetch_sub(1);
        }
        
        Node* new_node = new Node(std::move(key), std::move(value));
        add_to_front(new_node);
        shard_map[new_node->key] = new_node;
    }

private:
    void touch_node(Node* node) {
        std::unique_lock list_lock(list_lock_);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = head_->next;
        node->prev = head_;
        head_->next->prev = node;
        head_->next = node;
    }
    
    void add_to_front(Node* node) {
        std::unique_lock list_lock(list_lock_);
        node->next = head_->next;
        node->prev = head_;
        head_->next->prev = node;
        head_->next = node;
    }
    
    void evict_lru() {
        std::unique_lock list_lock(list_lock_);
        Node* lru = tail_->prev;
        if (lru == head_) return;
        
        lru->prev->next = tail_;
        tail_->prev = lru->prev;
        
        size_t shard = shard_index(lru->key);
        std::unique_lock shard_lock(shard_locks_[shard]);
        shards_[shard].erase(lru->key);
        delete lru;
    }
};

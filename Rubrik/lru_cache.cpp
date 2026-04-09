#include <unordered_map>
#include <string>
#include <memory>
#include <shared_mutex>
#include <atomic>
#include <optional>
#include <mutex>
#include <iostream>


//Manual Doubly Linked List Node



class ConcurrentLRUCache {
public:

    struct Node {
        std::string key;
        std::string value;
        Node* prev;
        Node* next;
        Node(std::string k, std::string v) 
            : key(std::move(k)), value(std::move(v)), prev(nullptr), next(nullptr) {}
    }; 

    ConcurrentLRUCache(size_t max_size) : max_size_(max_size) {
        head_ = new Node("", "");  // Sentinel head
        tail_ = new Node("", "");  // Sentinel tail
        head_->next = tail_;
        tail_->prev = head_;
    }
    
    ~ConcurrentLRUCache() {
        std::unique_lock lock(rw_lock_);
        Node* curr = head_->next;
        while (curr != tail_) {
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
        delete head_;
        delete tail_;
    }
    
    std::optional<std::string> get(const std::string& key) {
        std::shared_lock lock(rw_lock_);
        auto it = map_.find(key);
        if (it == map_.end()) return std::nullopt;
        
        move_to_front(it->second);
        return it->second->value;
    }
    
    void put(std::string key, std::string value) {
        std::unique_lock lock(rw_lock_);
        
        auto map_it = map_.find(key);
        if (map_it != map_.end()) {
            map_it->second->value = std::move(value);
            move_to_front(map_it->second);
            return;
        }
        
        Node* new_node = new Node(std::move(key), std::move(value));
        move_to_front(new_node);
        map_[new_node->key] = new_node;
        
        if (++cur_size_ > max_size_) {
            Node* lru = tail_->prev;
            lru->prev->next = tail_;
            tail_->prev = lru->prev;
            map_.erase(lru->key);
            delete lru;
            cur_size_--;
        }
    }

       std::atomic<size_t> cur_size_;

private:
    void move_to_front(Node* node) {
        std::unique_lock list_lock(list_lock_);
        // Remove from current position
        node->prev->next = node->next;
        node->next->prev = node->prev;
        
        // Insert after head (MRU position)
        node->next = head_->next;
        node->prev = head_;
        head_->next->prev = node;
        head_->next = node;
    }
    
    std::unordered_map<std::string, Node*> map_;
    Node* head_;
    Node* tail_;
    mutable std::shared_mutex rw_lock_;
 
    size_t max_size_;
};

int main() {
    ConcurrentLRUCache cache(3);
    
    cache.put("A", "1");  // A:1
    cache.put("B", "2");  // A:1, B:2  
    cache.put("C", "3");  // A:1, B:2, C:3
    
    // Should output 1, move A to front: C:3, B:2, A:1
    if (auto val = cache.get("A")) std::cout << *val << std::endl;
    
    cache.put("D", "4");  // Evict B: C:3, A:1, D:4
    
    // Test eviction
    std::cout << "Cache size after eviction: " 
              << cache.cur_size_.load() << std::endl;
    return 0;
    }

/* Circular List Visualization
text 
Initial: head <-> tail
After put(A): head <-> A <-> tail  
After put(B): head <-> B <-> A <-> tail
After get(A): head <-> A <-> B <-> tail  // A moved to front
Evict: remove tail->prev (B) when full  */
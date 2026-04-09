#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <cstdint>
#include <cstring>

#define HASHSIZE 1024

struct Node {
    std::string key;
    int value;
    std::shared_ptr<Node> next;
    
    Node(const std::string& k, int v, std::shared_ptr<Node> n = nullptr)
        : key(k), value(v), next(n) {}
};

struct Bucket {
    std::shared_ptr<Node> head;
    std::mutex lock;
};

class Hashtable {
private:
    std::unique_ptr<Bucket[]> buckets;
    
    static constexpr uint32_t hash(const std::string& key) {
        uint32_t h = 0;
        for (char c : key) {
            h = h * 31 + static_cast<unsigned char>(c);
        }
        return h % HASHSIZE;
    }
    
public:
    Hashtable() : buckets(std::make_unique<Bucket[]>(HASHSIZE)) {
        // Buckets are already zero-initialized, mutexes default-constructed
    }
    
    void insert(const std::string& key, int value) {
        uint32_t idx = hash(key);
        std::unique_lock<std::mutex> lock(buckets[idx].lock);
        
        auto node = buckets[idx].head;
        while (node) {
            if (node->key == key) {
                const_cast<int&>(node->value) = value;  // Update existing
                return;
            }
            node = node->next;
        }
        
        // Insert new node at head
        auto new_node = std::make_shared<Node>(key, value, buckets[idx].head);
        buckets[idx].head = new_node;
    }
    
    bool find(const std::string& key, int& out_value) const {
        uint32_t idx = hash(key);
        std::shared_lock<std::mutex> lock(buckets[idx].lock);  // Read lock
        
        auto node = buckets[idx].head;
        while (node) {
            if (node->key == key) {
                out_value = node->value;
                return true;
            }
            node = node->next;
        }
        return false;
    }
    
    void remove(const std::string& key) {
        uint32_t idx = hash(key);
        std::unique_lock<std::mutex> lock(buckets[idx].lock);
        
        auto* node_ptr = &buckets[idx].head;
        while (*node_ptr) {
            if ((*node_ptr)->key == key) {
                *node_ptr = (*node_ptr)->next;  // Unlink using shared_ptr assignment
                return;
            }
            node_ptr = &((*node_ptr)->next);
        }
    }
};

// Example usage and test
int main() {
    Hashtable ht;
    
    // Insert some values
    ht.insert("key1", 100);
    ht.insert("key2", 200);
    ht.insert("key1", 150);  // Update existing
    
    // Find
    int value;
    if (ht.find("key1", value)) {
        std::cout << "key1: " << value << std::endl;  // 150
    }
    
    // Remove
    ht.remove("key1");
    std::cout << "After remove, key1 found: " << ht.find("key1", value) << std::endl;
    
    return 0;
}

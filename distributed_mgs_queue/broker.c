struct Message {
    uint64_t offset;
    char key;
    char value;
    time_t timestamp;
    bool delivered;
};

struct PartitionLog {
    Message *messages;    // append-only, on-disk log, mmap-backed
    size_t size;
    pthread_mutex_t lock;
    // Replica management, leader election if needed
};

struct Broker {
    PartitionLog partitions[MAX_PARTITIONS];
    bool is_leader[MAX_PARTITIONS];
    // Connections to other brokers for replication
    // Zookeeper client for cluster state
};

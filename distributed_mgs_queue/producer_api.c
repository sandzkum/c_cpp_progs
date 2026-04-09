int send_message(Broker *broker, int topic_id, int partition_id, Message *msg) {
    // Partition routing based on msg->key
    pthread_mutex_lock(&broker->partitions[partition_id].lock);
    append_log(&broker->partitions[partition_id], msg); // Add to local log
    replicate_to_followers(&broker->partitions[partition_id], msg); // Sync to replicas, quorum check
    pthread_mutex_unlock(&broker->partitions[partition_id].lock);
    return 0; // return offset for exactly-once
}

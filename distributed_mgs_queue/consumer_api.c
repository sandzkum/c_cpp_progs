int poll_message(Broker *broker, int topic_id, int partition_id, uint64_t *offset, Message *out_msg) {
    pthread_mutex_lock(&broker->partitions[partition_id].lock);
    if (*offset < broker->partitions[partition_id].size) {
        *out_msg = broker->partitions[partition_id].messages[*offset];
        (*offset)++;
        // Optional: mark delivery, commit offset for durability
    } else {
        // No new message
        pthread_mutex_unlock(&broker->partitions[partition_id].lock);
        return -1;
    }
    pthread_mutex_unlock(&broker->partitions[partition_id].lock);
    return 0;
}

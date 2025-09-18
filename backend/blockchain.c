#include "blockchain.h"

// Create a new blockchain
Blockchain* create_blockchain() {
    Blockchain* blockchain = (Blockchain*)malloc(sizeof(Blockchain));
    if (!blockchain) {
        fprintf(stderr, "Error: Failed to allocate memory for blockchain\n");
        return NULL;
    }
    
    // Create genesis block
    blockchain->genesis = create_block(0, "Genesis Block - Process Audit System Started", "0");
    if (!blockchain->genesis) {
        free(blockchain);
        return NULL;
    }
    
    blockchain->last = blockchain->genesis;
    blockchain->length = 1;
    
    return blockchain;
}

// Create a new block
Block* create_block(int index, const char* data, const char* prev_hash) {
    Block* block = (Block*)malloc(sizeof(Block));
    if (!block) {
        fprintf(stderr, "Error: Failed to allocate memory for block\n");
        return NULL;
    }
    
    block->index = index;
    strncpy(block->data, data, DATA_SIZE - 1);
    block->data[DATA_SIZE - 1] = '\0';
    block->timestamp = time(NULL);
    strncpy(block->prev_hash, prev_hash, HASH_SIZE - 1);
    block->prev_hash[HASH_SIZE - 1] = '\0';
    block->next = NULL;
    
    // Calculate hash for this block
    calculate_hash(block);
    
    return block;
}

// Calculate SHA-256 hash for a block
void calculate_hash(Block* block) {
    // Create a string containing all block data for hashing
    char block_string[2048];
    snprintf(block_string, sizeof(block_string), "%d%s%ld%s", 
             block->index, block->data, block->timestamp, block->prev_hash);
    
    // Calculate SHA-256 hash
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)block_string, strlen(block_string), hash);
    
    // Convert hash to hex string
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(block->hash + (i * 2), "%02x", hash[i]);
    }
    block->hash[HASH_SIZE - 1] = '\0';
}

// Verify the integrity of the blockchain
int verify_chain(Blockchain* blockchain) {
    if (!blockchain || !blockchain->genesis) {
        return 0;
    }
    
    Block* current = blockchain->genesis;
    char temp_hash[HASH_SIZE];
    
    while (current) {
        // Store current hash
        strcpy(temp_hash, current->hash);
        
        // Recalculate hash
        calculate_hash(current);
        
        // Check if hash matches
        if (strcmp(temp_hash, current->hash) != 0) {
            printf("Block %d: Hash verification failed\n", current->index);
            return 0;
        }
        
        // Check previous hash link (except for genesis block)
        if (current->index > 0 && current->next) {
            if (strcmp(current->next->prev_hash, current->hash) != 0) {
                printf("Block %d: Previous hash link verification failed\n", current->next->index);
                return 0;
            }
        }
        
        current = current->next;
    }
    
    return 1;
}

// Add a new block to the blockchain
void add_block(Blockchain* blockchain, const char* data) {
    if (!blockchain || blockchain->length >= MAX_BLOCKS) {
        fprintf(stderr, "Error: Cannot add block - blockchain full or invalid\n");
        return;
    }
    
    Block* new_block = create_block(blockchain->length, data, blockchain->last->hash);
    if (!new_block) {
        return;
    }
    
    blockchain->last->next = new_block;
    blockchain->last = new_block;
    blockchain->length++;
}

// Print blockchain in human-readable format
void print_blockchain(Blockchain* blockchain) {
    if (!blockchain) {
        printf("Blockchain is empty\n");
        return;
    }
    
    printf("\n=== BLOCKCHAIN PROCESS AUDIT LOG ===\n");
    printf("Total Blocks: %d\n\n", blockchain->length);
    
    Block* current = blockchain->genesis;
    while (current) {
        printf("Block #%d\n", current->index);
        printf("Timestamp: %s", ctime(&current->timestamp));
        printf("Data: %s\n", current->data);
        printf("Previous Hash: %s\n", current->prev_hash);
        printf("Hash: %s\n", current->hash);
        printf("----------------------------------------\n");
        current = current->next;
    }
}

// Print a single block in JSON format
void print_block_json(Block* block) {
    if (!block) return;
    
    printf("{\n");
    printf("  \"index\": %d,\n", block->index);
    printf("  \"data\": \"%s\",\n", block->data);
    printf("  \"timestamp\": %ld,\n", block->timestamp);
    printf("  \"prev_hash\": \"%s\",\n", block->prev_hash);
    printf("  \"hash\": \"%s\"\n", block->hash);
    printf("}");
}

// Convert entire blockchain to JSON format
char* blockchain_to_json(Blockchain* blockchain) {
    if (!blockchain) {
        return strdup("{\"error\": \"Blockchain is empty\"}");
    }
    
    // Calculate required buffer size
    size_t buffer_size = 1024 * blockchain->length; // Rough estimate
    char* json = (char*)malloc(buffer_size);
    if (!json) {
        return strdup("{\"error\": \"Memory allocation failed\"}");
    }
    
    strcpy(json, "{\n  \"blockchain\": [\n");
    
    Block* current = blockchain->genesis;
    int first = 1;
    
    while (current) {
        if (!first) {
            strcat(json, ",\n");
        }
        first = 0;
        
        char block_json[1024];
        snprintf(block_json, sizeof(block_json),
                "    {\n"
                "      \"index\": %d,\n"
                "      \"data\": \"%s\",\n"
                "      \"timestamp\": %ld,\n"
                "      \"prev_hash\": \"%s\",\n"
                "      \"hash\": \"%s\"\n"
                "    }",
                current->index, current->data, current->timestamp,
                current->prev_hash, current->hash);
        
        strcat(json, block_json);
        current = current->next;
    }
    
    strcat(json, "\n  ],\n");
    strcat(json, "  \"length\": ");
    char length_str[32];
    sprintf(length_str, "%d", blockchain->length);
    strcat(json, length_str);
    strcat(json, "\n}");
    
    return json;
}

// Free blockchain memory
void free_blockchain(Blockchain* blockchain) {
    if (!blockchain) return;
    
    Block* current = blockchain->genesis;
    while (current) {
        Block* next = current->next;
        free(current);
        current = next;
    }
    
    free(blockchain);
}

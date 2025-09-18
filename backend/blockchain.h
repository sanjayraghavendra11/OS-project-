#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/sha.h>
#include <openssl/evp.h>

// Maximum number of blocks in the blockchain
#define MAX_BLOCKS 100
#define HASH_SIZE 65  // 64 chars + null terminator for SHA-256 hex string
#define DATA_SIZE 1024  // Maximum size for process log data

// Block structure
typedef struct Block {
    int index;
    char data[DATA_SIZE];
    time_t timestamp;
    char prev_hash[HASH_SIZE];
    char hash[HASH_SIZE];
    struct Block* next;
} Block;

// Blockchain structure
typedef struct Blockchain {
    Block* genesis;
    Block* last;
    int length;
} Blockchain;

// Function declarations
Blockchain* create_blockchain();
Block* create_block(int index, const char* data, const char* prev_hash);
void calculate_hash(Block* block);
int verify_chain(Blockchain* blockchain);
void add_block(Blockchain* blockchain, const char* data);
void print_blockchain(Blockchain* blockchain);
void print_block_json(Block* block);
void free_blockchain(Blockchain* blockchain);
char* blockchain_to_json(Blockchain* blockchain);

#endif // BLOCKCHAIN_H

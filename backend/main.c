#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#ifdef _WIN32
#include <windows.h>
#define PLATFORM_WINDOWS
#else
#include <unistd.h>
#endif
#include "blockchain.h"
#include "log_capture.h"

// Global variables
static Blockchain* blockchain = NULL;
static int running = 1;

// Signal handler for graceful shutdown
void signal_handler(int sig) {
    printf("\nReceived signal %d. Shutting down gracefully...\n", sig);
    running = 0;
}

// Print usage information
void print_usage(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -h, --help     Show this help message\n");
    printf("  -j, --json     Output in JSON format\n");
    printf("  -v, --verify   Verify blockchain integrity\n");
    printf("  -c, --count N  Capture N process logs (default: 10)\n");
    printf("  -i, --interval N  Capture interval in seconds (default: 5)\n");
    printf("\nExample: %s -j -c 5 -i 3\n", program_name);
}

// Main function
int main(int argc, char* argv[]) {
    // Parse command line arguments
    int json_output = 0;
    int verify_chain_flag = 0;
    int capture_count = 10;
    int interval = 5;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-j") == 0 || strcmp(argv[i], "--json") == 0) {
            json_output = 1;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verify") == 0) {
            verify_chain_flag = 1;
        } else if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--count") == 0) {
            if (i + 1 < argc) {
                capture_count = atoi(argv[++i]);
                if (capture_count <= 0) capture_count = 10;
            }
        } else if (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--interval") == 0) {
            if (i + 1 < argc) {
                interval = atoi(argv[++i]);
                if (interval <= 0) interval = 5;
            }
        }
    }
    
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    printf("=== Blockchain-Based Process Auditing System ===\n");
    printf("Platform: ");
#ifdef PLATFORM_WINDOWS
    printf("Windows\n");
#else
    printf("Linux\n");
#endif
    printf("Capture Count: %d processes\n", capture_count);
    printf("Interval: %d seconds\n", interval);
    printf("Output Format: %s\n", json_output ? "JSON" : "Human-readable");
    printf("===============================================\n\n");
    
    // Create blockchain
    blockchain = create_blockchain();
    if (!blockchain) {
        fprintf(stderr, "Error: Failed to create blockchain\n");
        return 1;
    }
    
    printf("Blockchain initialized with genesis block\n");
    
    // Main loop for process auditing
    int capture_round = 0;
    while (running && capture_round < capture_count) {
        printf("\n--- Capture Round %d ---\n", capture_round + 1);
        
        // Capture process logs
        char log_buffer[8192];
        if (capture_process_logs(log_buffer, sizeof(log_buffer)) == 0) {
            // Add process log to blockchain
            add_block(blockchain, log_buffer);
            printf("Added process log to blockchain (Block #%d)\n", blockchain->length - 1);
            
            // Verify blockchain integrity
            if (verify_chain(blockchain)) {
                printf("Blockchain integrity verified ✓\n");
            } else {
                printf("Blockchain integrity verification failed ✗\n");
            }
        } else {
            printf("Error: Failed to capture process logs\n");
        }
        
        capture_round++;
        
        // Wait for next capture (unless this is the last round)
        if (running && capture_round < capture_count) {
            printf("Waiting %d seconds for next capture...\n", interval);
#ifdef PLATFORM_WINDOWS
            Sleep(interval * 1000);
#else
            sleep(interval);
#endif
        }
    }
    
    // Final output
    printf("\n=== FINAL BLOCKCHAIN STATE ===\n");
    printf("Total blocks created: %d\n", blockchain->length);
    
    if (verify_chain_flag) {
        printf("\nPerforming final blockchain verification...\n");
        if (verify_chain(blockchain)) {
            printf("✓ Blockchain integrity verified successfully\n");
        } else {
            printf("✗ Blockchain integrity verification failed\n");
        }
    }
    
    // Output blockchain
    if (json_output) {
        printf("\n=== JSON OUTPUT ===\n");
        char* json_output = blockchain_to_json(blockchain);
        if (json_output) {
            printf("%s\n", json_output);
            free(json_output);
        }
    } else {
        print_blockchain(blockchain);
    }
    
    // Save blockchain to file
    FILE* file = fopen("blockchain_log.txt", "w");
    if (file) {
        char* json_output = blockchain_to_json(blockchain);
        if (json_output) {
            fprintf(file, "%s\n", json_output);
            free(json_output);
        }
        fclose(file);
        printf("\nBlockchain saved to blockchain_log.txt\n");
    }
    
    // Cleanup
    free_blockchain(blockchain);
    printf("\nBlockchain-based process auditing completed.\n");
    
    return 0;
}

// (Removed custom sleep wrapper in favor of direct platform-specific calls above)

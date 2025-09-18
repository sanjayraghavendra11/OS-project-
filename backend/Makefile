# Makefile for Blockchain-Based Process Auditing System
# Supports both Windows (MinGW) and Linux

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -lssl -lcrypto

# Platform detection
ifeq ($(OS),Windows_NT)
    PLATFORM = windows
    EXECUTABLE = blockchain.exe
    OPENSSL_INCLUDE = -I"C:/OpenSSL/include"
    OPENSSL_LIB = -L"C:/OpenSSL/lib"
    LDFLAGS += -lpsapi -ladvapi32
else
    PLATFORM = linux
    EXECUTABLE = blockchain
    OPENSSL_INCLUDE = -I/usr/include/openssl
    OPENSSL_LIB = -L/usr/lib/x86_64-linux-gnu
    LDFLAGS += -lpthread
endif

# Source files
SOURCES = main.c blockchain.c log_capture.c
OBJECTS = $(SOURCES:.c=.o)
HEADERS = blockchain.h log_capture.h

# Default target
all: $(EXECUTABLE)

# Build the main executable
$(EXECUTABLE): $(OBJECTS)
	@echo "Building $(EXECUTABLE) for $(PLATFORM)..."
	$(CC) $(OBJECTS) -o $(EXECUTABLE) $(OPENSSL_LIB) $(LDFLAGS)
	@echo "Build completed successfully!"

# Compile object files
%.o: %.c $(HEADERS)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $(OPENSSL_INCLUDE) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(OBJECTS) $(EXECUTABLE) *.exe
	@echo "Clean completed!"

# Install dependencies (Linux)
install-deps-linux:
	@echo "Installing dependencies for Linux..."
	sudo apt-get update
	sudo apt-get install -y build-essential libssl-dev
	@echo "Dependencies installed!"

# Install dependencies (Windows - requires manual installation)
install-deps-windows:
	@echo "For Windows, please install the following manually:"
	@echo "1. MinGW-w64 (https://www.mingw-w64.org/)"
	@echo "2. OpenSSL for Windows (https://slproweb.com/products/Win32OpenSSL.html)"
	@echo "3. Add OpenSSL include and lib paths to your system PATH"
	@echo "4. Update OPENSSL_INCLUDE and OPENSSL_LIB paths in this Makefile"

# Run the application
run: $(EXECUTABLE)
	@echo "Running blockchain process auditor..."
	./$(EXECUTABLE) -j -c 5 -i 2

# Run with JSON output
run-json: $(EXECUTABLE)
	@echo "Running with JSON output..."
	./$(EXECUTABLE) -j -c 10 -i 3

# Run with verification
run-verify: $(EXECUTABLE)
	@echo "Running with blockchain verification..."
	./$(EXECUTABLE) -v -c 5 -i 2

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(EXECUTABLE)

# Release build
release: CFLAGS += -DNDEBUG
release: $(EXECUTABLE)

# Help target
help:
	@echo "Available targets:"
	@echo "  all              - Build the executable (default)"
	@echo "  clean            - Remove build artifacts"
	@echo "  run              - Build and run with default settings"
	@echo "  run-json         - Build and run with JSON output"
	@echo "  run-verify       - Build and run with verification"
	@echo "  debug            - Build with debug symbols"
	@echo "  release          - Build optimized release version"
	@echo "  install-deps-linux   - Install dependencies on Linux"
	@echo "  install-deps-windows - Show Windows dependency instructions"
	@echo "  help             - Show this help message"
	@echo ""
	@echo "Usage examples:"
	@echo "  make                    # Build the executable"
	@echo "  make run                # Build and run"
	@echo "  make clean              # Clean build files"
	@echo "  make install-deps-linux # Install Linux dependencies"

# Phony targets
.PHONY: all clean install-deps-linux install-deps-windows run run-json run-verify debug release help

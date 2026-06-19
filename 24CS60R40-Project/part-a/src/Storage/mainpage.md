/**
@mainpage BlinkDB Storage Engine Documentation

@section intro_sec Introduction
Welcome to BlinkDB - a high-performance storage engine combining multiple caching strategies with persistent B-tree storage. Designed for efficient data management with Redis-like interface capabilities.

@section features_sec Key Features
- **Multi-Level Caching System**:
  - L1: Adaptive Replacement Cache (ARC)
  - L2: Least Recently Used (LRU)
  - L3: Least Frequently Used (LFU)
  - L4: Time-To-Live (TTL) Cache
  - L5: Random Replacement Cache
- **Persistent B-Tree Storage** with O(log n) operations
- **Multiple Data Formats Support**:
  - Binary serialization/deserialization
  - CSV import/export
  - JSON serialization
- **Redis Protocol-Compatible Server** with epoll-based I/O
- **Workload Generation** for performance testing

@section usage_sec Basic Usage
Include the required headers and instantiate the storage engine:
@code{.cpp}
#include "storage_engine.cpp"

int main() {
    StorageEngine<int, std::string> storage(
        10,    // B-tree degree
        50,    // L1 Cache (ARC) size
        100,   // L2 Cache (LRU) size 
        5000,  // L3 Cache (LFU) size
        120,   // L4 TTL in seconds
        100000 // L5 Cache size
    );
    
    storage.set(42, "Answer");
    std::cout << "Value: " << storage.get(42) << std::endl;
    return 0;
}
@endcode

@section modules_sec Core Components

@subsection caching_sub Caching Subsystem
| Class                        | Eviction Policy         | Key Features                          |
|------------------------------|-------------------------|---------------------------------------|
| @ref ARCCache                | Adaptive Replacement    | Balances recency/frequency            |
| @ref LRUCache                | Least Recently Used     | Doubly-linked list + hash map         |
| @ref LFUCache                | Least Frequently Used   | Frequency map + node structure        |
| @ref TTLCache                | Time-Based Expiration   | Automatic entry invalidation          |
| @ref RandomReplacementCache  | Random Selection        | O(1) eviction operations              |

@subsection storage_sub Persistent Storage
The **B-Tree Structure** provides:
- Self-balancing properties for efficient operations
- Batch loading for large datasets
- Cross-platform serialization:
  - Binary (compact format)
  - CSV (human-readable)
  - JSON (web-friendly)

@section server_sec Server Interface
Redis-like commands via TCP/IP:
@code
SET <key> <value>  # Store key-value pair
GET <key>          # Retrieve value
DEL <key>          # Delete entry
PING               # Server healthcheck
CONFIG GET *       # View server settings
@endcode

Start server with:
@code{.bash}
./server --port 8080 --max-connections 10000
@endcode

@section persistence_sec Data Persistence
Supported formats with automatic backups:
- **Binary Format**:
  - Fastest I/O performance
  - Exact memory representation
- **CSV Format**:
  - Comma-separated key-value pairs
  - Spreadsheet compatible
- **JSON Format**:
  - Structured data storage
  - Web service friendly

@section workload_sec Workload Generation
Generate synthetic datasets:
@code{.bash}
./generate input.txt
@endcode

/**




#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <list>
#include <readline/readline.h>
#include <readline/history.h>
#include "btree.cpp"
#include <csignal>
#include <string>
#include <sstream>
#include <algorithm>

#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <fstream>
#include <sstream>
#include <ctime>
#include <chrono>
#include <filesystem>
#include <iostream>

using namespace std;

#define PORT 8080
#define MAX_EVENTS 10000
#define BUF_SIZE 1024
#define BACKUP_TIME 60

namespace fs = std::filesystem;
volatile int running = 1;

void handle_sigint(int sig)
{
    running = 0;
}

int set_nonblock(int fd)
{
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1)
        return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef _WIN32
void enableANSI()
{
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#else
void enableANSI() {} // No-op for non-Windows systems
#endif

// ANSI Color Codes
const string COLOR_RESET = "\033[0m";
const string COLOR_CYAN = "\033[36m";
const string COLOR_GREEN = "\033[32m";
const string COLOR_RED = "\033[31m";
const string COLOR_YELLOW = "\033[33m";
const string COLOR_BLUE = "\033[34m";

volatile sig_atomic_t stop = 0;

void signalHandler(int signum)
{
    stop = 1;
}

// Global counters for cache performance
int cacheHits = 0, cacheMisses = 0;


/**
 * \file storage_engine.cpp
 * \brief This file contains the implementation of storage engine methods.
 */

/**
 * \class LFUCache
 * \brief Description: Implements a Least Frequently Used (LFU) cache. This cache evicts items that are accessed least frequently when the capacity is exceeded.\n
 *  Key Features:\n
 *   Maintains a frequency map for tracking access frequencies.\n
 *   Uses a Node structure to store key, value, and frequency.\n
 *   Supports operations like get, put, and remove.\n
 */
template <typename K, typename V>
class LFUCache
{
private:
    struct Node
    {
        K key;
        V value;
        int freq;
        Node(K k, V v, int f) : key(k), value(v), freq(f) {}
    };

    int capacity, minFreq;
    unordered_map<K, Node *> keyMap;          // Key to node
    unordered_map<int, list<Node *>> freqMap; // Frequency to nodes list

    void updateFreq(K key)
    {
        auto it = keyMap[key];
        int freq = it->freq;
        freqMap[freq].remove(it);
        if (freqMap[freq].empty())
        {
            freqMap.erase(freq);
            if (minFreq == freq)
                minFreq++;
        }

        it->freq++;
        if (freqMap.find(it->freq) == freqMap.end())
        {
            freqMap[it->freq] = {};
        }
        freqMap[it->freq].push_front(it);
    }

public:
    LFUCache(int cap) : capacity(cap), minFreq(0) {}

    bool get(const K &key, V &value)
    {
        if (keyMap.find(key) == keyMap.end())
            return false;
        value = keyMap[key]->value;
        updateFreq(key);
        return true;
    }

    void put(const K &key, const V &value)
    {
        if (capacity == 0)
            return;

        if (keyMap.find(key) != keyMap.end())
        {
            keyMap[key]->value = value;
            updateFreq(key);
        }
        else
        {
            if (keyMap.size() >= capacity)
            {
                auto evictIt = freqMap[minFreq].back();
                freqMap[minFreq].pop_back();
                keyMap.erase(evictIt->key);
                if (freqMap[minFreq].empty())
                    freqMap.erase(minFreq);
            }

            minFreq = 1;
            Node *newNode = new Node(key, value, 1);
            if (freqMap.find(1) == freqMap.end())
            {
                freqMap[1] = {};
            }
            freqMap[1].push_front(newNode);
            keyMap[key] = newNode;
        }
    }

    void remove(const K &key)
    {
        if (keyMap.find(key) == keyMap.end())
            return;

        auto it = keyMap[key];
        int freq = it->freq;
        freqMap[freq].remove(it);
        keyMap.erase(key);
        if (freqMap[freq].empty())
        {
            freqMap.erase(freq);
            if (minFreq == freq)
                minFreq++;
        }
        delete it; // Free memory
    }
};



/**
 * \class LRUCache
 * \brief Description: Implements a Least Recently Used (LRU) cache. Items that have not been accessed recently are evicted when the capacity is exceeded.\n
 *   Key Features:\n
 *   Uses a doubly linked list (lruList) and an unordered map (cache) for efficient access and eviction.\n
 *   Supports operations like get, put, and remove.\n
 */
template <typename K, typename V>
class LRUCache
{
private:
    int capacity;
    list<pair<K, V>> lruList; // Stores (key, value)
    unordered_map<K, typename list<pair<K, V>>::iterator> cache;

public:
    LRUCache(int cap) : capacity(cap) {}

    bool get(const K &key, V &value)
    {
        if (cache.find(key) == cache.end())
            return false;
        lruList.splice(lruList.begin(), lruList, cache[key]);
        value = cache[key]->second;
        return true;
    }

    void put(const K &key, const V &value)
    {
        if (cache.find(key) != cache.end())
        {
            cache[key]->second = value;
            lruList.splice(lruList.begin(), lruList, cache[key]);
        }
        else
        {
            if (lruList.size() >= capacity)
            {
                K lruKey = lruList.back().first;
                cache.erase(lruKey);
                lruList.pop_back();
            }
            lruList.emplace_front(key, value);
            cache[key] = lruList.begin();
        }
    }

    void remove(const K &key)
    {
        if (cache.find(key) == cache.end())
            return;

        lruList.erase(cache[key]); // Remove from list
        cache.erase(key);          // Remove from map
    }
};




/**
 * \class ARCCache
 * \brief Description: Implements an Adaptive Replacement Cache (ARC). ARC dynamically adjusts between recency-based and frequency-based caching to optimize performance.\n
 *   Key Features:\n
 *   Maintains multiple lists (T1, B1, T2, B2) to manage recency and frequency.\n
 *   Supports operations like get, put, and remove.\n
 *   Dynamically adjusts cache partitioning using parameter p.\n
 */
template <typename K, typename V>
class ARCCache
{
private:
    int capacity, p;
    list<K> T1, B1, T2, B2;
    unordered_map<K, V> valueMap;
    unordered_map<K, bool> keyMap;

    bool contains(const list<K> &lst, const K &key)
    {
        for (const auto &k : lst)
        {
            if (k == key)
                return true;
        }
        return false;
    }

public:
    ARCCache(int cap) : capacity(cap), p(0) {}

    bool get(const K &key, V &value)
    {
        if (keyMap.find(key) == keyMap.end())
            return false;

        if (contains(T1, key))
        {
            T1.remove(key);
            T2.push_front(key);
        }
        else if (contains(T2, key))
        {
            T2.remove(key);
            T2.push_front(key);
        }

        value = valueMap[key];
        return true;
    }

    void put(const K &key, const V &value)
    {
        if (capacity == 0)
            return;

        if (keyMap.find(key) != keyMap.end())
        {
            valueMap[key] = value;
            V tempValue; // Create a temporary variable to avoid const reference issue
            get(key, tempValue);
            return;
        }

        if (T1.size() + T2.size() >= capacity)
        {
            if (!T1.empty() && (T1.size() > p || (contains(B2, key) && T1.size() == p)))
            {
                K removedKey = T1.back();
                T1.pop_back();
                B1.push_front(removedKey);
                keyMap.erase(removedKey);
                valueMap.erase(removedKey);
            }
            else
            {
                K removedKey = T2.back();
                T2.pop_back();
                B2.push_front(removedKey);
                keyMap.erase(removedKey);
                valueMap.erase(removedKey);
            }
        }

        T1.push_front(key);
        keyMap[key] = true;
        valueMap[key] = value;
    }

    void remove(const K &key)
    {
        if (keyMap.find(key) == keyMap.end())
            return;

        if (contains(T1, key))
        {
            T1.remove(key);
        }
        else if (contains(T2, key))
        {
            T2.remove(key);
        }

        keyMap.erase(key);
        valueMap.erase(key);
    }
};




/**
 * \class RandomReplacementCache
 * \brief Description: Implements a cache with random replacement policy. When the cache exceeds its capacity, it randomly evicts an item.\n
 *   Key Features:\n
 *   Uses an unordered map (cache) for storage.\n
 *   Supports operations like get, put, and remove\n
 */
template <typename K, typename V>
class RandomReplacementCache
{
private:
    int capacity;
    unordered_map<K, V> cache;

public:
    RandomReplacementCache(int cap) : capacity(cap) {}

    bool get(const K &key, V &value)
    {
        if (cache.find(key) != cache.end())
        {
            value = cache[key];
            return true;
        }
        return false;
    }

    void put(const K &key, const V &value)
    {
        if (cache.size() >= capacity)
        {
            // Randomly select a key to evict
            auto it = cache.begin();
            std::advance(it, rand() % cache.size());
            cache.erase(it);
        }
        cache[key] = value;
    }

    void remove(const K &key)
    {
        cache.erase(key);
    }
};




/**
 * \class TTLCache
 * \brief Description: Implements a Time-To-Live (TTL) cache. Each item has an expiration time, after which it is invalidated.\n
 *   Key Features:\n
 *   Uses a CacheEntry structure to store value and expiration time.\n
 *   Automatically removes expired entries during access.\n
 *   Supports operations like get, put, and remove.\n
 */
#include <chrono>
template <typename K, typename V>
class TTLCache
{
private:
    struct CacheEntry
    {
        V value;
        std::chrono::steady_clock::time_point expirationTime;

        CacheEntry() : value(V{}), expirationTime(std::chrono::steady_clock::time_point()) {} // Default constructor
        CacheEntry(V v, std::chrono::seconds ttl) : value(v), expirationTime(std::chrono::steady_clock::now() + ttl) {}
    };

    std::unordered_map<K, CacheEntry> cache;
    std::chrono::seconds defaultTTL;

public:
    TTLCache(std::chrono::seconds ttl) : defaultTTL(ttl) {}

    bool get(const K &key, V &value)
    {
        if (cache.find(key) == cache.end())
            return false;

        auto &entry = cache[key];
        if (entry.expirationTime <= std::chrono::steady_clock::now())
        {
            cache.erase(key);
            return false;
        }

        value = entry.value;
        return true;
    }

    void put(const K &key, const V &value)
    {
        cache[key] = CacheEntry(value, defaultTTL);
    }

    void remove(const K &key)
    {
        cache.erase(key);
    }
};



/**
 * \class StorageEngine
 * \brief Description: A comprehensive storage engine that integrates multiple caching strategies (ARC, LRU, LFU, TTL, Random Replacement) with a B-tree for persistent storage.\n
 *  Key Features:\n
    Provides multi-level caching (l1Cache to l5Cache).
    Uses a B-tree for persistent data management.\n
    Supports operations like set, get, and del.\n
    Includes utility functions for saving/loading data in various formats (CSV, JSON, binary).\n
    Offers workload generation and backup functionalities.\n
 */

template <typename K, typename V>
class StorageEngine
{
private:
    ARCCache<K, V> l1Cache;               // L1 Cache (ARC)
    LRUCache<K, V> l2Cache;               // L2 Cache (LRU)
    LFUCache<K, V> l3Cache;               // L3 Cache (LFU)
    TTLCache<K, V> l4Cache;               // L4 Cache (TTL)
    RandomReplacementCache<K, V> l5Cache; // L5 Cache (RandomReplacement)
    Btree<pair<K, V>> btree;              // btree

public:
    StorageEngine(int degree, int l1Size, int l2Size, int l3Size, int l4TimeInSec, int l5Size)
        : btree(degree), l1Cache(l1Size), l2Cache(l2Size), l3Cache(l3Size),
          l4Cache(std::chrono::seconds(l4TimeInSec)),
          l5Cache(l5Size)
    {
    }

    bool set(const K &key, const V &value)
    {
        btree.insert({key, value});
        return true;
    }

    V get(const K &key)
    {
        V value;
        if (l1Cache.get(key, value))
        {
            cacheHits++;
            
            return value;
        }

        if (l2Cache.get(key, value))
        {
            l1Cache.put(key, value); 
            cacheHits++;
            
            return value;
        }
        if (l3Cache.get(key, value))
        {
            l1Cache.put(key, value); 
            l2Cache.put(key, value);
            cacheHits++;
          
            return value;
        }
        if (l4Cache.get(key, value))
        {
            l1Cache.put(key, value); 
            l2Cache.put(key, value);
            l3Cache.put(key, value);
            cacheHits++;
           
            return value;
        }
        if (l5Cache.get(key, value))
        {
            l1Cache.put(key, value); 
            l2Cache.put(key, value);
            l3Cache.put(key, value);
            l4Cache.put(key, value);
            cacheHits++;
  
            return value;
        }

        cacheMisses++;

        pair<K, V> result = btree.search({key, V{}});
        if (result.first == key)
        {
            l1Cache.put(key, result.second);
            l2Cache.put(key, result.second);
            l3Cache.put(key, result.second);
            l4Cache.put(key, result.second);
            l5Cache.put(key, result.second);
            return result.second;
        }
        
        return "";
    }

    bool del(const K &key)
    {
        V value;

        l1Cache.remove(key); //  Remove from L1 Cache
        l2Cache.remove(key); //  Remove from L2 Cache
        l3Cache.remove(key); //  Remove from L3 Cache
        l4Cache.remove(key); //  Remove from L4 Cache
        l5Cache.remove(key); //  Remove from L1 Cache
        btree.remove({key, V{}});
        return true;
    }

    void display() { btree.traverse(); }
    void saveToFile(const string &filename) { btree.saveToBinaryFile(filename); }
    void loadFromFile(const string &filename) { btree.loadFromBinaryFile(filename); }
    void saveToCSV(const string &filename) { btree.saveToCSV(filename); }
    void loadFromCSV(const string &filename) { btree.loadFromCSV(filename); }
    void saveToJSON(const string &filename) { btree.saveToJSON(filename); }
    void loadFromJSON(const string &filename) { btree.loadFromJSON(filename); }
    void LoadBatch(const string &filename, const int BatchSize) { btree.loadFileInBatches(filename, BatchSize); }
    void generateWorkload(const string &filename, int numOperations)
    {
        ofstream file(filename);
        if (!file)
        {
            cerr << "Error: Could not open file for writing." << endl;
            return;
        }

        unordered_set<int> validKeys; // Stores keys that have been SET
        vector<int> keyList;          // Maintain insertion order for valid keys
        srand(time(0));

        for (int i = 0; i < numOperations; ++i)
        {
            int operationType = rand() % 3; // 0 -> SET, 1 -> GET, 2 -> DEL
            int key = rand() % 5000;        // Limit keys within 0-4999

            if (operationType == 0 || validKeys.empty())
            {
                // Ensure at least some SET operations
                validKeys.insert(key);
                keyList.push_back(key);
                file << "SET " << key << " value" << key << "\n";
            }
            else if (operationType == 1 && !validKeys.empty())
            {
                // GET only valid keys
                int validKey = keyList[rand() % keyList.size()];
                file << "GET " << validKey << "\n";
            }
            else if (operationType == 2 && !validKeys.empty())
            {
                // DEL only valid keys
                int validKey = keyList[rand() % keyList.size()];
                file << "DEL " << validKey << "\n";
                validKeys.erase(validKey);
            }
        }

        file.close();
        cout << "Workload file '" << filename << "' generated successfully.\n";
    }

    std::string getCurrentTimestamp()
    {
        // Get current time point
        auto now = std::chrono::system_clock::now();

        // Convert to time_t (seconds)
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::tm *now_tm = std::localtime(&now_c);

        // Get fractional seconds (milliseconds & microseconds)
        auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        auto now_us = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()) % 1000000;

        // Format the timestamp
        std::ostringstream oss;
        oss << std::put_time(now_tm, "%d-%m-%Y-%H%M%S")                    // Date-Time (Day-Month-Year-HHMMSS)
            << "-" << std::setw(3) << std::setfill('0') << now_ms.count()  // Milliseconds
            << "-" << std::setw(6) << std::setfill('0') << now_us.count(); // Microseconds

        return oss.str();
    }

    void saveBTree()
    {

        fs::create_directory("temp");
        std::string filename = "temp/" + getCurrentTimestamp() + ".csv";
        std::ofstream file(filename);

        if (!file)
        {
            std::cerr << "Error creating backup file!" << std::endl;
            return;
        }

        saveToCSV(filename);
        file.close();
    }

    bool loadLatestBTree()
    {
        fs::create_directory("temp");
        std::vector<fs::path> files;
        for (auto &entry : fs::directory_iterator("temp"))
        {
            if (entry.path().extension() == ".csv")
            {
                files.push_back(entry.path());
            }
        }

        if (files.empty())
        {

            return false;
        }

        std::sort(files.begin(), files.end());
        std::ifstream file(files.back());
        if (!file)
        {
            std::cerr << "Error opening backup file!" << std::endl;
            return false;
        }

        loadFromCSV(files.back().string());
        std::string tempDir = "temp";
        cleanOldFiles(tempDir);
        file.close();
        return true;
    }

    void cleanOldFiles(const std::string &directory)
    {
        std::vector<fs::path> files;

        // Collect all files in the directory
        for (const auto &entry : fs::directory_iterator(directory))
        {
            if (entry.is_regular_file())
            {
                files.push_back(entry.path());
            }
        }

        // Keep only the latest file
        if (files.size() > 1)
        {
            std::sort(files.begin(), files.end()); // Sort files lexicographically (oldest first)
            for (size_t i = 0; i < files.size() - 1; ++i)
            {
                fs::remove(files[i]); // Delete old files
            }
        }
    }
};


std::vector<std::string> parse_resp(const std::string &input)
{
    std::vector<std::string> tokens;
    std::istringstream stream(input);
    std::string line;
    while (std::getline(stream, line, '\r'))
    {
        if (!line.empty() && line[0] != '\n')
            tokens.push_back(line);
    }
    return tokens;
}



std::string handle_command(const std::vector<std::string> &tokens, StorageEngine<int, std::string> &storage)
{
    if (tokens.empty())
        return "-Error: Invalid command format\r\n";

    std::string cmd = tokens[0]; // Command name

    if (cmd == "SET" && tokens.size() == 3)
    {
        int key = std::stoi(tokens[1]);
        storage.set(key, tokens[2]);
        return "+OK\r\n";
    }
    else if (cmd == "GET" && tokens.size() == 2)
    {
        int key = std::stoi(tokens[1]);
        if (storage.get(key) != "")
        {
            return "$" + std::to_string(storage.get(key).size()) + "\r\n" + storage.get(key) + "\r\n";
        }
        return "$-1\r\n";
    }
    else if (cmd == "DEL" && tokens.size() == 2)
    {
        int key = std::stoi(tokens[1]);
        if (storage.del(key))
            return ":1\r\n";
        return ":0\r\n";
    }
    else if (cmd == "CONFIG" && tokens.size() >= 3 && tokens[1] == "GET")
    {
        // Handle CONFIG GET *
        if (tokens[2] == "*")
        {
            // Example response with mock configuration data
            return "*4\r\n$4\r\nport\r\n$4\r\n8080\r\n$7\r\ndatabases\r\n$1\r\n1\r\n";
        }
        else
        {
            // Return RESP Null Bulk String for unsupported keys
            return "$-1\r\n";
        }
    }
    else if (cmd == "PING")
    {
        return "+PONG\r\n";
    }
    else
    {
        return "-Error: Unsupported command or invalid arguments\r\n";
    }
}


int main()
{
    int degree = 10;
    int l1CacheSize = 50;
    int l2CacheSize = 100;
    int l3CacheSize = 5000;
    int l4TimeInSec = 120;
    int l5CacheSize = 100000;
    StorageEngine<int, string> storage(degree, l1CacheSize, l2CacheSize, l3CacheSize, l4TimeInSec, l5CacheSize);
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    set_nonblock(server_fd);
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, SOMAXCONN) == -1)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    int epoll_fd = epoll_create1(0);
    if (epoll_fd == -1)
    {
        perror("epoll_create1");
        exit(EXIT_FAILURE);
    }

    struct epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = server_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event);

    printf("Redis-like server running on port %d...\n", PORT);

    while (true)
    {
        struct epoll_event events[MAX_EVENTS];
        int n = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);
        if (n == -1 && errno != EINTR)
        {
            perror("epoll_wait");
            break;
        }

        for (int i = 0; i < n; i++)
        {
            if (events[i].data.fd == server_fd)
            {
                int client_fd = accept(server_fd, NULL, NULL);
                if (client_fd == -1)
                    continue;
                set_nonblock(client_fd);
                struct epoll_event client_event{};
                client_event.events = EPOLLIN;
                client_event.data.fd = client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &client_event);
                std::cout << "New client connected: " << client_fd << std::endl;
            }
            else
            {
                char buf[BUF_SIZE];
                ssize_t count = read(events[i].data.fd, buf, sizeof(buf) - 1);
                if (count <= 0)
                {
                    close(events[i].data.fd);
                    continue;
                }
                buf[count] = '\0';
                std::vector<std::string> tokens = parse_resp(buf);
                std::string response = handle_command(tokens, storage);
                write(events[i].data.fd, response.c_str(), response.size());
            }
        }
    }
    close(server_fd);
    close(epoll_fd);
    return 0;
}

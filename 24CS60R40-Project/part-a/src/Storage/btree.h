#ifndef BTREE_H
#define BTREE_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

// Overload operator<< to print pairs
template <typename T1, typename T2>
ostream &operator<<(ostream &os, const pair<T1, T2> &p)
{
    return os  << p.first << " " << p.second ;
}

template <typename T>
struct KeyExtractor {
    T operator()(const T& item) const {
        return item; // Return the item itself for generic types
    }
};

// Specialization for pairs to return the first element as the key
template <typename K, typename V>
struct KeyExtractor<std::pair<K, V>> {
    K operator()(const std::pair<K, V>& item) const {
        return item.first;
    }
};


/**
 * \file btree.h
 * \brief This file contains the declaration of Btree.
 */

/**
 * \class Btree
 * \brief
 * The Btree class is a generic implementation of a B-Tree data structure in C++. A B-Tree is a self-balancing tree that maintains sorted data and allows efficient searches, sequential access, insertions, and deletions in logarithmic time. It is widely used in databases and file systems. \n
 *  Key Features \n                                                                                                                                                                                                                                                                               
 *  Template-Based Design:\n
 *  The class is templated to work with any data type, enabling flexibility to store integers, strings, or custom objects.
 *  A KeyExtractor is used to extract keys from objects (e.g., pairs).
 *  Node Structure: \n
 *  Each node contains: \n
 *  An array of keys (keys). \n
 *  An array of child pointers (C). \n
 *  Metadata like the number of keys (n), minimum degree (t), and whether the node is a leaf (leaf). \n
 *  Operations Supported: \n
 *  Insertion: Adds new elements while maintaining the B-Tree properties. \n
 *  Deletion: Removes elements and rebalances the tree if necessary. \n
 *  Search: Finds elements efficiently using binary search within nodes. \n 
 *  Traversal: Prints all elements in sorted order. \n  
 *  Persistence Support: \n
 *  Save and load the tree from files in binary, CSV, or JSON formats. \n
 *  Batch loading from files for efficient data insertion. \n
 *  Public Methods \n \n
 *  insert(T k): \n
 *  Inserts a key k into the B-Tree. Handles cases where the root is full by splitting it and increasing the tree height. \n 
 *  remove(T k):  \n 
 *  Removes a key k from the B-Tree. Handles complex cases like removing from internal nodes by replacing with a predecessor or successor. \n 
 *  search(T k): \n 
 *  Searches for a key k in the tree and returns it if found; otherwise, returns a default value. \n 
 *  traverse(): \n  \n
 *  Traverses the entire tree and prints all keys in sorted order. \n \n
 *  Persistence Methods: \n 
 *  saveToBinaryFile(const string &filename)  \n 
 *  loadFromBinaryFile(const string &filename) \n 
 *  saveToCSV(const string &filename) \n 
 *  loadFromCSV(const string &filename) \n 
 *  saveToJSON(const string &filename) \n 
 *  loadFromJSON(const string &filename) \n \n
 *  Batch Loading: \n 
 *  loadFileInBatches(const string &filename, const int BATCH_SIZE): Efficiently loads large datasets into the B-Tree. \n 
 *  Private Methods  \n 
 *  Node Management:  \n 
 *  split_child(int i, node *&y, node *&x): Splits a full child node. \n 
    insert_not_full(T k, node *&x): Inserts into a non-full node. \n \n
    Deletion Helpers: \n 
    removeFromLeaf(int idx, node *&root): Removes a key from a leaf node. \n  
    removeFromNonLeaf(int idx, node *&root): Removes a key from an internal node. \n 
    getPred(int idx, node *&root): Gets the predecessor of a key. \n 
    getSucc(int idx, node *&root): Gets the successor of a key. \n 
    merge(int idx, node *&root): Merges two child nodes. \n 
    Borrowing keys from siblings (borrowFromPrev, borrowFromNext) and filling underflow nodes (fill). \n 
    Persistence Helpers: \n 
    Functions to save/load nodes in different formats (binary, CSV, JSON). \n 
    Key Data Members \n 
    Root Node (node *root): \n 
    The starting point of the B-Tree. \n 
    Minimum Degree (int t):  \n 
    Determines the range of keys each node can hold. \n
    Key Extractor (KeyExtractor<T> keyExtractor): \n 
    Used to extract keys for comparison (useful for custom data types like pairs). \n 

 */
template <typename T>
class Btree
{
private:
    struct node
    {
        T *keys;   // Array for keys
        node **C;  // Array of child pointers
        int n;     // Number of keys in the node
        int t;     // Minimum degree (defines the range for the number of keys)
        bool leaf; // True if the node is a leaf
        node(int t, bool leaf)
        {
            this->t = t;
            this->leaf = leaf;
            keys = new T[2 * t - 1]; // Max (2t-1) keys
            C = new node *[2 * t];   // Max (2t) children

            // Initialize the number of keys as 0
            n = 0; // Initialize number of keys to 0
        }
    };
    node *root;

    int t;
    KeyExtractor<T> keyExtractor;

    void insert(T k, node *&root);
    void traverse(node *&root);
    node *search(T k, node *&root);
    void remove(T k, node *&root);

    int findKey(T k, node *&root);
    void removeFromLeaf(int idx, node *&root);
    void removeFromNonLeaf(int idx, node *&root);
    T getPred(int idx, node *&root);
    T getSucc(int idx, node *&root);
    void merge(int idx, node *&root);
    void borrowFromNext(int idx, node *&root);
    void borrowFromPrev(int idx, node *&root);
    void fill(int idx, node *&root);
    void insert_not_full(T k, node *&x);
    void split_child(int i, node *&y, node *&x);


    node* loadNode(ifstream &inFile);
    void saveNode(node *&root, ofstream &outFile);
    void saveNodeCSV(node *&root, ofstream &outFile);
    void saveNodeJSON(node *&root, ofstream &outFile, bool isFirstNode);
public:
    typedef node *Bnode;
    // Btree(int t)
    // {
    //     root = NULL;
    //     this->t = t;
    // }
    Btree(int t) {
        this->t = t;
        root = nullptr;
        // keyExtractor = KeyExtractor<T>();
    }

    void insert(T k);
    void traverse();
    T search(T k);
    void remove(T k);

    void loadFromBinaryFile(const string &filename);
    void saveToBinaryFile(const string &filename);
    void saveToCSV(const string &filename);
    void loadFromCSV(const string &filename);
    void saveToJSON(const string &filename);
    void loadFromJSON(const string &filename) ;
    void loadFileInBatches(const string &filename,const int  BATCH_SIZE);
    

};


#endif // BTREE_H
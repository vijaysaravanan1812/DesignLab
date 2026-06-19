
#include<iostream>
#include <vector>

#include"btree.h"

using namespace std;

/**
 * \file LoadFromFile.cpp
 * \brief This file contains the implementation of
 *  Load Methods: \n
 *  loadFromBinaryFile(const string &filename) \n 
 *  loadFromCSV(const string &filename) \n 
 *  loadFromJSON(const string &filename) \n
 */
template <typename T>
void Btree<T>::loadFromBinaryFile(const string &filename) {
    ifstream inFile(filename, ios::binary);
    if (!inFile) {
        cerr << "Error opening file for reading!\n";
        return;
    }
    root = loadNode(inFile);
    inFile.close();
    cout << "Tree loaded from " << filename << endl;
}

template <typename T>
typename Btree<T>::node *Btree<T>::loadNode(ifstream &inFile) {
    int numKeys;
    inFile.read(reinterpret_cast<char *>(&numKeys), sizeof(numKeys));

    if (inFile.eof()) return nullptr;

    node *newNode = new node(t, false);
    newNode->n = numKeys;
    newNode->keys = new T[2 * t - 1];  // Ensure keys array is allocated
    newNode->C = new node *[2 * t];    // Ensure children array is allocated

    inFile.read(reinterpret_cast<char *>(newNode->keys), sizeof(T) * numKeys);
    inFile.read(reinterpret_cast<char *>(&newNode->leaf), sizeof(newNode->leaf));

    if (!newNode->leaf) {
        for (int i = 0; i <= numKeys; i++) {
            newNode->C[i] = loadNode(inFile);
        }
    }
    return newNode;
}




template <typename T>
void Btree<T>::loadFromCSV(const string &filename) {
    ifstream inFile(filename);
    if (!inFile) {
        cerr << "Error opening file for reading!\n";
        return;
    }

    string line;
    while (getline(inFile, line)) {
        size_t commaPos = line.find(',');
        if (commaPos != string::npos) {
            int key = stoi(line.substr(0, commaPos));
            string value = line.substr(commaPos + 1);
            insert({key, value});
        }
    }

    inFile.close();
    cout << "Tree loaded from " << filename << " (CSV format)" << endl;
}

template<typename T>
void Btree<T>::loadFromJSON(const std::string &filename) {
    std::ifstream inFile(filename);
    if (!inFile) {
        std::cerr << "Error opening file for reading!\n";
        return;
    }

    std::stringstream buffer;
    buffer << inFile.rdbuf();
    std::string content = buffer.str();
    size_t pos = 0;

    while ((pos = content.find("{", pos)) != std::string::npos) {
        size_t keyPos = content.find("\"key\":", pos);
        size_t valuePos = content.find("\"value\":", pos);

        if (keyPos == std::string::npos || valuePos == std::string::npos)
            break;

        keyPos += 6;
        size_t keyEnd = content.find(",", keyPos);
        int key = stoi(content.substr(keyPos, keyEnd - keyPos));

        size_t valueStart = content.find("\"", valuePos + 8) + 1;
        size_t valueEnd = content.find("\"", valueStart);
        std::string value = content.substr(valueStart, valueEnd - valueStart);

        insert({key, value});
        pos = valueEnd;
    }

    inFile.close();
    cout << "Tree loaded from " << filename << " (JSON format)" << endl;
}

template<typename T>
// Load input file in batches
void Btree<T>::loadFileInBatches(const string &filename, const int BATCH_SIZE) {
    ifstream inFile(filename);
    if (!inFile) {
        cerr << "Error opening file for reading!\n";
        return;
    }

    string line;
    std::vector<pair<int, string>> batch;
    int count = 0;

    cout << "Loading data in batches...\n";
    int countBatch = 0;
    while (getline(inFile, line)) {
        size_t commaPos = line.find(',');
        if (commaPos != string::npos) {
            int key = stoi(line.substr(0, commaPos));
            string value = line.substr(commaPos + 1);
            batch.emplace_back(key, value);
            count++;
        }

        if (count == BATCH_SIZE) {
            for (const auto &record : batch) {
                this->insert(record);  // Fix: Use -> instead of .
            }
            batch.clear();
            count = 0;
            cout << "Loaded "<<countBatch + 1 <<" Batch Size : "<< BATCH_SIZE << " records...\n";
            countBatch++;
        }
    }

    // Insert any remaining records
    if (!batch.empty()) {
        for (const auto &record : batch) {
            this->insert(record);
        }
        cout << "Loaded remaining " << batch.size() << " records.\n";
    }

    cout << "Finished loading data from " << filename << "\n";
    inFile.close();
}


// Explicit instantiation for the types
template class Btree<pair<int, string>>;

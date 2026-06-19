#include <iostream>
#include <fstream>
#include <unordered_set>
#include <cstdlib>
#include <ctime>

using namespace std;

/**
 * \file generate.cpp
 * \brief This file contains the implementation of
 *  Generating 1000 unique key-value pairs \n
 */

int main() {
    const string filename = "input.txt";
    
    // Check and delete input.txt if it exists
    if (remove(filename.c_str()) == 0) {
        cout << "Deleted existing input.txt file.\n";
    }

    ofstream outFile(filename);
    if (!outFile) {
        cerr << "Error opening file for writing!\n";
        return 1;
    }

    srand(time(nullptr));
    unordered_set<int> keys;
    int numPairs = 1000000;

    cout << "Generating 1000 unique key-value pairs...\n";

    while (keys.size() < numPairs) {
        int key = rand() % 1000000 + 1; // Random key in range [1, 10000]
        if (keys.find(key) == keys.end()) {
            keys.insert(key);
            outFile << key << ",Value" << key << "\n";
        }
    }

    outFile.close();
    cout << "Data saved to input.txt!\n";

    return 0;
}

// Let me know if you want me to integrate this with your B-tree loading logic! 🚀
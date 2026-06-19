

#include<iostream>

#include"btree.h"

using namespace std;
/**
 * \file persistent.cpp
 * \brief This file contains the implementation of 
  *  Persistence Methods: \n 
 *  saveToBinaryFile(const string &filename)  \n 
 *  saveToCSV(const string &filename) \n 
 *  saveToJSON(const string &filename) \n 

 */


template <typename T>
void Btree<T>::saveToBinaryFile(const string &filename) {
    ofstream outFile(filename, ios::binary);
    if (!outFile) {
        cerr << "Error opening file for writing!\n";
        return;
    }
    saveNode(root, outFile);
    outFile.close();
    cout << "Tree saved to " << filename << endl;
}

template <typename T>
void Btree<T>::saveNode(node *&root, ofstream &outFile) {
    if (root == nullptr) return;

    outFile.write(reinterpret_cast<char *>(&root->n), sizeof(root->n)); // Save number of keys
    outFile.write(reinterpret_cast<char *>(root->keys), sizeof(T) * root->n); // Save keys

    outFile.write(reinterpret_cast<char *>(&root->leaf), sizeof(root->leaf)); // Save leaf status

    if (!root->leaf) {
        for (int i = 0; i <= root->n; i++) {
            saveNode(root->C[i], outFile); // Recursively save children
        }
    }
}

template <typename T>
void Btree<T>::saveToCSV(const string &filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cerr << "Error opening file for writing!\n";
        return;
    }

    saveNodeCSV(root, outFile);
    outFile.close();
    cout << "Tree saved to " << filename << " (CSV format)" << endl;
}

template <typename T>
void Btree<T>::saveNodeCSV(node *&root, ofstream &outFile) {
    if (root == nullptr) return;

    for (int i = 0; i < root->n; i++) {
        outFile << root->keys[i].first << "," << root->keys[i].second << "\n";
    }

    if (!root->leaf) {
        for (int i = 0; i <= root->n; i++) {
            saveNodeCSV(root->C[i], outFile);
        }
    }
}

template <typename T>
void Btree<T>::saveToJSON(const string &filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cerr << "Error opening file for writing!\n";
        return;
    }

    outFile << "[\n";
    saveNodeJSON(root, outFile, true);
    outFile << "\n]\n";

    outFile.close();
    cout << "Tree saved to " << filename << " (JSON format)" << endl;
}

template <typename T>
void Btree<T>::saveNodeJSON(node *&root, ofstream &outFile, bool isFirstNode) {
    if (root == nullptr) return;

    for (int i = 0; i < root->n; i++) {
        if (!isFirstNode) outFile << ",\n";
        outFile << "  { \"key\": " << root->keys[i].first
                << ", \"value\": \"" << root->keys[i].second << "\" }";
        isFirstNode = false;
    }

    if (!root->leaf) {
        for (int i = 0; i <= root->n; i++) {
            saveNodeJSON(root->C[i], outFile, isFirstNode);
        }
    }
}


// Explicit instantiation for the types you use
template class Btree<pair<int, string>>;

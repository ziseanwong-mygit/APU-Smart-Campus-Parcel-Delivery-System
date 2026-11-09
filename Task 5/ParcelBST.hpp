#ifndef PARCEL_BST_HPP
#define PARCEL_BST_HPP

#include <string>
#include "Parcel.hpp"
using namespace std;

// ---------------------------------------------------------------------------
// Task 5 - Parcel Category Organisation Module
// Binary search tree of parcel records keyed on Parcel ID. The tree is always a self-balancing
// AVL tree: after every insert and delete it rotates so that the two subtrees of any node differ in
// height by at most 1, which keeps search, insert and delete at O(log n) in the worst case.
// ---------------------------------------------------------------------------
class ParcelBST {
private:
    struct Node {
        Parcel data;
        Node* left;
        Node* right;
        int height;          // height of the subtree rooted here (a leaf has height 1)
        Node(const Parcel& p) : data(p), left(0), right(0), height(1) {}
    };

    Node* root;
    int count;

    // balancing helpers
    static int heightOf(Node* n);
    static void updateHeight(Node* n);
    static int balanceFactor(Node* n);
    static Node* rotateLeft(Node* x);
    static Node* rotateRight(Node* y);
    Node* rebalance(Node* n);

    // recursive operations
    Node* insertNode(Node* n, const Parcel& p, bool& inserted);
    Node* removeNode(Node* n, const string& id, bool& removed);
    static Node* minNode(Node* n);
    Node* findNode(const string& id) const;
    void destroy(Node* n);

    // traversals (typeFilter == "" means show every parcel)
    void inorder(Node* n, const string& typeFilter, int& shown) const;
    void printStructure(Node* n, int depth) const;
    void countByType(Node* n, int counts[]) const;

    static void printHeader();
    static void printRow(const Parcel& p);

public:
    ParcelBST();
    ~ParcelBST();
    ParcelBST(const ParcelBST&) = delete;             // pass the tree by reference, never copy it
    ParcelBST& operator=(const ParcelBST&) = delete;

    // Core operations. On failure the reason is written to message.
    bool insert(const Parcel& p, string& message);
    const Parcel* search(const string& parcelID) const;      // 0 if not found
    bool update(const string& oldID, const Parcel& updated, string& message);
    bool remove(const string& parcelID, string& message);

    // Search by category: prints every parcel of that category in Parcel ID order.
    // Returns the number found (0 = valid category but no parcels), or -1 when nothing could be
    // searched (invalid category name, or empty tree). The reason or result is written to message.
    int searchByCategory(const string& category, string& message) const;

    // Display (each prints a notice if the tree is empty)
    void displayInorder(const string& typeFilter = "") const;   // sorted by Parcel ID
    void displayStructure() const;                              // sideways tree picture
    void displayParcel(const Parcel& p) const;                  // one parcel, detailed

    // Frees every node (the integrated system rebuilds the tree from Task 1's parcels).
    void clear();

    bool isEmpty() const { return root == 0; }
    int size() const { return count; }
    int height() const { return heightOf(root); }
};

#endif

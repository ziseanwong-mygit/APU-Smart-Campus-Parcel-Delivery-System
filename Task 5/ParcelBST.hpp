#ifndef PARCEL_BST_HPP
#define PARCEL_BST_HPP

#include <string>
#include <iosfwd>
#include "Parcel.hpp"
using namespace std;

// ---------------------------------------------------------------------------
// Task 5 - Parcel Category Organisation Module
// Binary search tree of parcel records keyed on Parcel ID.
// Constructed with useAVL = true the tree rebalances itself with rotations
// (worst case O(log n)); with false it is a plain BST (worst case O(n)).
// ---------------------------------------------------------------------------
class ParcelBST {
private:
    struct Node {
        Parcel data;
        Node* left;
        Node* right;
        int height;          // maintained in both modes so height() can compare them
        Node(const Parcel& p) : data(p), left(0), right(0), height(1) {}
    };

    // Minimal linked queue of node pointers, used only by level-order traversal.
    struct QueueItem {
        Node* node;
        QueueItem* next;
    };

    Node* root;
    int count;
    bool useAVL;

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
    void preorder(Node* n, int& shown) const;
    void postorder(Node* n, int& shown) const;
    void printStructure(Node* n, int depth) const;
    void countByType(Node* n, int counts[]) const;
    void writePreorder(Node* n, ostream& out) const;

    static void printHeader();
    static void printRow(const Parcel& p);

public:
    ParcelBST(bool balanced = true);
    ~ParcelBST();

    // Core operations. On failure the reason is written to message.
    bool insert(const Parcel& p, string& message);
    const Parcel* search(const string& parcelID) const;      // 0 if not found
    bool update(const string& oldID, const Parcel& updated, string& message);
    bool remove(const string& parcelID, string& message);
    // Changes only the status of a parcel (used by Tasks 1-3 when a status changes).
    bool updateStatus(const string& parcelID, const string& newStatus, string& message);

    // Display / traversal (each prints a notice if the tree is empty)
    void displayInorder(const string& typeFilter = "") const;   // sorted by Parcel ID
    void displayPreorder() const;                               // root first, for saving/rebuilding
    void displayPostorder() const;                              // children first, as used by delete
    void displayLevelOrder() const;                             // level by level, shows shape
    void displayStructure() const;                              // sideways tree picture
    void displayCategorySummary() const;
    void displayParcel(const Parcel& p) const;                  // one parcel, detailed

    // File persistence: one comma-separated record per line, written in
    // preorder (parents before children). A plain BST reloads with exactly the same shape;
    // an AVL tree may rotate while reloading, so it keeps the same records but can differ in shape.
    bool saveToFile(const string& path, string& message) const;
    bool loadFromFile(const string& path, string& message);   // merges into the tree

    bool isEmpty() const { return root == 0; }
    int size() const { return count; }
    int height() const { return heightOf(root); }
    bool isBalancedMode() const { return useAVL; }
};

#endif

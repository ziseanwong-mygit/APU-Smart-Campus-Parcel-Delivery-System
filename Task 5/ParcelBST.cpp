#include "ParcelBST.hpp"
#include <iostream>
#include <iomanip>
#include <fstream>
using namespace std;

// ---------------------------------------------------------------------------
// Balancing helpers
// ---------------------------------------------------------------------------
int ParcelBST::heightOf(Node* n) { return n ? n->height : 0; }

void ParcelBST::updateHeight(Node* n) {
    int l = heightOf(n->left), r = heightOf(n->right);
    n->height = 1 + (l > r ? l : r);
}

int ParcelBST::balanceFactor(Node* n) {
    return n ? heightOf(n->left) - heightOf(n->right) : 0;
}

//   y            x
//  / \          / \
// x   C   ->   A   y
// / \              / \
//A   B            B   C
ParcelBST::Node* ParcelBST::rotateRight(Node* y) {
    Node* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    return x;
}

ParcelBST::Node* ParcelBST::rotateLeft(Node* x) {
    Node* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// Refresh the height, then restore |balance factor| <= 1 with rotations if needed.
ParcelBST::Node* ParcelBST::rebalance(Node* n) {
    updateHeight(n);

    int bf = balanceFactor(n);
    if (bf > 1) {                                   // left heavy
        if (balanceFactor(n->left) < 0)             // left-right case
            n->left = rotateLeft(n->left);
        return rotateRight(n);
    }
    if (bf < -1) {                                  // right heavy
        if (balanceFactor(n->right) > 0)            // right-left case
            n->right = rotateRight(n->right);
        return rotateLeft(n);
    }
    return n;
}

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------
ParcelBST::ParcelBST(bool) : root(0), count(0) {}

ParcelBST::~ParcelBST() { destroy(root); }

void ParcelBST::clear() {
    destroy(root);
    root = 0;
    count = 0;
}

// Postorder: children must be freed before their parent.
void ParcelBST::destroy(Node* n) {
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

// ---------------------------------------------------------------------------
// Insert
// ---------------------------------------------------------------------------
ParcelBST::Node* ParcelBST::insertNode(Node* n, const Parcel& p, bool& inserted) {
    if (!n) {
        inserted = true;
        return new Node(p);
    }
    if (p.parcelID < n->data.parcelID)
        n->left = insertNode(n->left, p, inserted);
    else if (p.parcelID > n->data.parcelID)
        n->right = insertNode(n->right, p, inserted);
    else
        return n;                                   // duplicate: tree unchanged
    return rebalance(n);
}

bool ParcelBST::insert(const Parcel& p, string& message) {
    string error = validateParcel(p);
    if (!error.empty()) {
        message = error;
        return false;
    }
    bool inserted = false;
    root = insertNode(root, p, inserted);
    if (!inserted) {
        message = "Duplicate Parcel ID: " + p.parcelID + " already exists.";
        return false;
    }
    count++;
    message = "Parcel " + p.parcelID + " inserted successfully.";
    return true;
}

// ---------------------------------------------------------------------------
// Search
// ---------------------------------------------------------------------------
ParcelBST::Node* ParcelBST::findNode(const string& id) const {
    Node* cur = root;
    while (cur) {
        if (id == cur->data.parcelID) return cur;
        cur = (id < cur->data.parcelID) ? cur->left : cur->right;
    }
    return 0;
}

const Parcel* ParcelBST::search(const string& parcelID) const {
    Node* n = findNode(parcelID);
    return n ? &n->data : 0;
}

// ---------------------------------------------------------------------------
// Remove: leaf, one child, or two children (inorder successor replaces node)
// ---------------------------------------------------------------------------
ParcelBST::Node* ParcelBST::minNode(Node* n) {
    while (n->left) n = n->left;
    return n;
}

ParcelBST::Node* ParcelBST::removeNode(Node* n, const string& id, bool& removed) {
    if (!n) return 0;

    if (id < n->data.parcelID) {
        n->left = removeNode(n->left, id, removed);
    } else if (id > n->data.parcelID) {
        n->right = removeNode(n->right, id, removed);
    } else {
        removed = true;
        if (!n->left || !n->right) {                // 0 or 1 child
            Node* child = n->left ? n->left : n->right;
            delete n;
            return child;
        }
        Node* successor = minNode(n->right);        // 2 children
        n->data = successor->data;
        bool ignored = false;
        n->right = removeNode(n->right, successor->data.parcelID, ignored);
    }
    return rebalance(n);
}

bool ParcelBST::remove(const string& parcelID, string& message) {
    if (isEmpty()) {
        message = "Cannot delete: the parcel structure is empty.";
        return false;
    }
    if (!isValidParcelID(parcelID)) {
        message = "Invalid Parcel ID (expected P + 4 digits, e.g. P1001).";
        return false;
    }
    bool removed = false;
    root = removeNode(root, parcelID, removed);
    if (!removed) {
        message = "Cannot delete: Parcel " + parcelID + " does not exist.";
        return false;
    }
    count--;
    message = "Parcel " + parcelID + " deleted successfully.";
    return true;
}

// ---------------------------------------------------------------------------
// Update. If the key is unchanged the record is overwritten in place; if the
// Parcel ID changes, the node is removed and re-inserted so BST order holds.
// ---------------------------------------------------------------------------
bool ParcelBST::update(const string& oldID, const Parcel& updated, string& message) {
    if (isEmpty()) {
        message = "Cannot update: the parcel structure is empty.";
        return false;
    }
    if (!isValidParcelID(oldID)) {
        message = "Invalid Parcel ID (expected P + 4 digits, e.g. P1001).";
        return false;
    }
    Node* target = findNode(oldID);
    if (!target) {
        message = "Cannot update: Parcel " + oldID + " does not exist.";
        return false;
    }
    string error = validateParcel(updated);
    if (!error.empty()) {
        message = error;
        return false;
    }

    if (updated.parcelID == oldID) {
        target->data = updated;
        message = "Parcel " + oldID + " updated successfully.";
        return true;
    }
    if (findNode(updated.parcelID)) {
        message = "Cannot change key: Parcel ID " + updated.parcelID + " already exists.";
        return false;
    }
    string ignored;
    remove(oldID, ignored);
    insert(updated, ignored);
    message = "Parcel " + oldID + " updated and re-keyed as " + updated.parcelID + ".";
    return true;
}

// ---------------------------------------------------------------------------
// Status-only update: the key is untouched, so the tree shape never changes.
// ---------------------------------------------------------------------------
bool ParcelBST::updateStatus(const string& parcelID, const string& newStatus, string& message) {
    if (isEmpty()) {
        message = "Cannot update status: the parcel structure is empty.";
        return false;
    }
    if (!isValidParcelID(parcelID)) {
        message = "Invalid Parcel ID (expected P + 4 digits, e.g. P1001).";
        return false;
    }
    Node* target = findNode(parcelID);
    if (!target) {
        message = "Cannot update status: Parcel " + parcelID + " does not exist.";
        return false;
    }
    if (!isValidStatus(newStatus)) {
        message = "Invalid Parcel Status.";
        return false;
    }
    string previous = target->data.status;
    target->data.status = newStatus;
    message = "Parcel " + parcelID + " status changed from " + previous + " to " + newStatus + ".";
    return true;
}

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------
// Column widths of the parcel table. Company is wide enough for the known company names
// (e.g. "City-Link Express"); only unusually long names and companies are cut for display.
static const int NAME_COLUMN = 24;       // shows up to 23 characters
static const int COMPANY_COLUMN = 20;    // shows up to 19 characters

void ParcelBST::printHeader() {
    cout << left << setw(11) << "Parcel ID" << setw(10) << "Recip. ID"
         << setw(NAME_COLUMN) << "Recipient Name" << setw(COMPANY_COLUMN) << "Company"
         << setw(25) << "Type/Category" << setw(22) << "Service"
         << setw(22) << "Arrival" << "Status" << endl;
    cout << string(11 + 10 + NAME_COLUMN + COMPANY_COLUMN + 25 + 22 + 22 + 20, '-') << endl;
}

void ParcelBST::printRow(const Parcel& p) {
    cout << left << setw(11) << p.parcelID << setw(10) << p.recipientID
         << setw(NAME_COLUMN) << p.recipientName.substr(0, NAME_COLUMN - 1)
         << setw(COMPANY_COLUMN) << p.deliveryCompany.substr(0, COMPANY_COLUMN - 1)
         << setw(25) << p.parcelType << setw(22) << p.serviceType
         << setw(22) << p.arrivalDateTime << p.status << endl;
}

void ParcelBST::displayParcel(const Parcel& p) const {
    cout << "  Parcel ID       : " << p.parcelID << endl
         << "  Recipient ID    : " << p.recipientID << endl
         << "  Recipient Name  : " << p.recipientName << endl
         << "  Delivery Company: " << p.deliveryCompany << endl
         << "  Type / Category : " << p.parcelType << endl
         << "  Service Type    : " << p.serviceType << endl
         << "  Arrival         : " << p.arrivalDateTime << endl
         << "  Status          : " << p.status << endl;
}

// ---------------------------------------------------------------------------
// Traversals
// ---------------------------------------------------------------------------
void ParcelBST::inorder(Node* n, const string& typeFilter, int& shown) const {
    if (!n) return;
    inorder(n->left, typeFilter, shown);
    if (typeFilter.empty() || n->data.parcelType == typeFilter) {
        printRow(n->data);
        shown++;
    }
    inorder(n->right, typeFilter, shown);
}

void ParcelBST::preorder(Node* n, int& shown) const {
    if (!n) return;
    printRow(n->data);
    shown++;
    preorder(n->left, shown);
    preorder(n->right, shown);
}

void ParcelBST::postorder(Node* n, int& shown) const {
    if (!n) return;
    postorder(n->left, shown);
    postorder(n->right, shown);
    printRow(n->data);
    shown++;
}

void ParcelBST::displayInorder(const string& typeFilter) const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    cout << "Inorder (left, node, right): the keys come out in ascending Parcel ID order, so this gives the sorted listing." << endl;
    printHeader();
    int shown = 0;
    inorder(root, typeFilter, shown);
    if (shown == 0) cout << "No parcels found in category: " << typeFilter << endl;
    else cout << shown << " record(s) shown." << endl;
}

void ParcelBST::displayPreorder() const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    cout << "Preorder (node, left, right): every parent is listed before its children, so the tree can be saved and rebuilt." << endl;
    printHeader();
    int shown = 0;
    preorder(root, shown);
    cout << shown << " record(s) shown." << endl;
}

void ParcelBST::displayPostorder() const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    cout << "Postorder (left, right, node): children are visited before their parent, the order used to free or delete a tree." << endl;
    printHeader();
    int shown = 0;
    postorder(root, shown);
    cout << shown << " record(s) shown." << endl;
}

// Level-order uses a small linked queue: visit a node, enqueue its children.
void ParcelBST::displayLevelOrder() const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    cout << "Level-order (one level at a time, using a queue): shows the tree's shape and how balanced it is." << endl;

    QueueItem* front = new QueueItem{root, 0};
    QueueItem* back = front;
    int level = 1, inLevel = 1, nextLevel = 0;
    cout << "Level 1: ";

    while (front) {
        Node* cur = front->node;
        QueueItem* used = front;
        front = front->next;
        if (!front) back = 0;
        delete used;

        cout << cur->data.parcelID << "  ";
        Node* kids[2] = {cur->left, cur->right};
        for (int i = 0; i < 2; i++) {
            if (!kids[i]) continue;
            QueueItem* item = new QueueItem{kids[i], 0};
            if (back) back->next = item; else front = item;
            back = item;
            nextLevel++;
        }
        if (--inLevel == 0 && front) {
            cout << endl << "Level " << ++level << ": ";
            inLevel = nextLevel;
            nextLevel = 0;
        }
    }
    cout << endl;
}

// Reverse inorder with indentation: tree drawn on its side, root at left.
void ParcelBST::printStructure(Node* n, int depth) const {
    if (!n) return;
    printStructure(n->right, depth + 1);
    cout << string(depth * 6, ' ') << n->data.parcelID << endl;
    printStructure(n->left, depth + 1);
}

void ParcelBST::displayStructure() const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    cout << "Parcel organisation structure (right branch on top, root at left):" << endl;
    printStructure(root, 0);
    cout << "Mode: AVL (self-balancing)"
         << " | Records: " << count << " | Height: " << height() << endl;
}

void ParcelBST::countByType(Node* n, int counts[]) const {
    if (!n) return;
    countByType(n->left, counts);
    for (int i = 0; i < PARCEL_TYPE_COUNT; i++)
        if (n->data.parcelType == PARCEL_TYPES[i]) counts[i]++;
    countByType(n->right, counts);
}

void ParcelBST::displayCategorySummary() const {
    if (isEmpty()) { cout << "No parcel records stored (structure is empty)." << endl; return; }
    int counts[PARCEL_TYPE_COUNT] = {0};
    countByType(root, counts);
    cout << "Parcels per category:" << endl;
    for (int i = 0; i < PARCEL_TYPE_COUNT; i++)
        cout << "  " << left << setw(25) << PARCEL_TYPES[i] << counts[i] << endl;
}

// ---------------------------------------------------------------------------
// Search by category. The tree is ordered by Parcel ID, so a category cannot be found by walking
// down the tree; instead one in-order walk (O(n)) prints the matches already sorted by Parcel ID.
// Returns the number found, 0 for a valid but empty category, -1 when nothing could be searched.
// ---------------------------------------------------------------------------
int ParcelBST::searchByCategory(const string& category, string& message) const {
    int index = -1;
    for (int i = 0; i < PARCEL_TYPE_COUNT; i++)
        if (category == PARCEL_TYPES[i]) index = i;
    if (index < 0) {
        message = "Invalid category '" + category + "'. Valid categories: ";
        for (int i = 0; i < PARCEL_TYPE_COUNT; i++)
            message += string(i == 0 ? "" : ", ") + PARCEL_TYPES[i];
        message += ".";
        return -1;
    }
    if (isEmpty()) {
        message = "Cannot search: the parcel structure is empty.";
        return -1;
    }
    int counts[PARCEL_TYPE_COUNT] = {0};
    countByType(root, counts);
    int found = counts[index];
    if (found == 0) {
        message = "No parcels found in category '" + category + "' (the category exists but has no parcels).";
        return 0;
    }
    printHeader();
    int shown = 0;
    inorder(root, category, shown);
    message = to_string(found) + " parcel(s) found in category '" + category + "'.";
    return found;
}

// ---------------------------------------------------------------------------
// File persistence
// Line format: parcelID,recipientID,name,company,type,service,arrival,status
// (no validated field can contain a comma, so no quoting is needed)
// ---------------------------------------------------------------------------
void ParcelBST::writePreorder(Node* n, ostream& out) const {
    if (!n) return;
    const Parcel& p = n->data;
    out << p.parcelID << ',' << p.recipientID << ',' << p.recipientName << ','
        << p.deliveryCompany << ',' << p.parcelType << ',' << p.serviceType << ','
        << p.arrivalDateTime << ',' << p.status << '\n';
    writePreorder(n->left, out);
    writePreorder(n->right, out);
}

bool ParcelBST::saveToFile(const string& path, string& message) const {
    if (isEmpty()) {
        message = "Nothing to save: the parcel structure is empty.";
        return false;
    }
    ofstream out(path.c_str());
    if (!out) {
        message = "Cannot open '" + path + "' for writing.";
        return false;
    }
    writePreorder(root, out);
    out.flush();
    if (!out) {
        message = "Error while writing '" + path + "'.";
        return false;
    }
    message = to_string(count) + " record(s) saved to '" + path + "'.";
    return true;
}

bool ParcelBST::loadFromFile(const string& path, string& message) {
    ifstream in(path.c_str());
    if (!in) {
        message = "Cannot open '" + path + "' for reading (file not found?).";
        return false;
    }

    int loaded = 0, skipped = 0, lineNo = 0;
    string line;
    while (getline(in, line)) {
        lineNo++;
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.empty()) continue;

        // split into exactly 8 comma-separated fields
        string field[8];
        int fieldCount = 0;
        size_t start = 0;
        bool reachedEnd = false;      // true once the last field (no comma after it) was read
        while (fieldCount < 8) {
            size_t comma = line.find(',', start);
            if (comma == string::npos) {
                field[fieldCount++] = line.substr(start);
                reachedEnd = true;
                break;
            }
            field[fieldCount++] = line.substr(start, comma - start);
            start = comma + 1;
        }
        string reason;
        // Fewer than 8 fields, or text left after the 8th comma-separated field (9+ fields).
        if (fieldCount != 8 || !reachedEnd) {
            reason = "expected 8 fields";
        } else {
            Parcel p = {field[0], field[1], field[2], field[3],
                        field[4], field[5], field[6], field[7]};
            if (!insert(p, reason)) { /* reason holds the failure */ }
            else { loaded++; continue; }
        }
        skipped++;
        cout << "  Line " << lineNo << " skipped: " << reason << endl;
    }

    if (loaded == 0 && skipped == 0) {
        message = "File '" + path + "' contains no records.";
        return false;
    }
    message = to_string(loaded) + " record(s) loaded from '" + path + "', "
            + to_string(skipped) + " skipped.";
    return loaded > 0;
}

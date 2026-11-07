// RecipientDirectory.hpp
// Purpose: the master list of known recipients (students and staff), used to check the Recipient ID and
// Recipient Name typed at registration ("invalid recipient information", requirement R5).
// It mirrors the Recipients sheet of the team workbook: data/task1_recipients.csv with the columns
// recipientId,recipientName,studentOrStaffId,recipientType,contactEmail.
//
// Data structure: a hand-written SINGLY LINKED LIST. Why a list and not a hash table or tree: the
// directory holds tens of records, is loaded once and is searched only when a parcel is registered or
// edited, so an O(n) search is instantly fast and the simplest structure is the easiest to explain.
// A hash table or BST here would be over-engineering. Records are appended at the tail so the list
// keeps file order (O(1) thanks to the tail pointer).
//
// Invariant: m_head is the first node, m_tail the last, m_size counts the nodes, and no two records
// share a Recipient ID (compared ignoring case).
#pragma once

#include <string>

#include "Result.hpp"
using namespace std;

namespace task1 {

// One recipient. All fields are plain text without commas, quotes or control characters.
struct RecipientRecord {
    string recipientId;
    string recipientName;
    string studentOrStaffId;
    string recipientType;
    string contactEmail;
};

class RecipientDirectory {
public:
    RecipientDirectory();
    ~RecipientDirectory();   // frees every node
    RecipientDirectory(const RecipientDirectory&) = delete;
    RecipientDirectory& operator=(const RecipientDirectory&) = delete;

    // Adds a record after validating it with the Validator rules (both Recipient ID styles, name rules)
    // and cleaning it (upper-case ID, collapsed name, trimmed text). Returns: fail with the reason for an
    // invalid field, a forbidden character, or a Recipient ID that is already listed.   O(n)
    OpResult add(const RecipientRecord& record);

    // The record with this Recipient ID (ignoring case), or nullptr.   O(n)
    const RecipientRecord* find(const string& recipientId) const;

    int size() const { return m_size; }   // O(1)
    void clear();                         // frees every node   O(n)

    // Replaces the content with the rows of a CSV file (first row = header). Rows that are blank are
    // ignored; rows with the wrong column count or invalid/duplicate data are skipped and counted.
    // A MISSING file is not an error: the directory is simply empty (loaded = 0).
    // Params: loaded / skipped receive the counts. Returns: success, or fail if the file cannot be read.   O(n^2)
    // (n rows, each add() scans the list for duplicates; fine for tens of recipients)
    OpResult loadFromCsv(const string& path, int& loaded, int& skipped);

    // Writes the header and every record to a CSV file. Returns: fail if the file cannot be written.   O(n)
    OpResult saveToCsv(const string& path) const;

    // Calls fn(const RecipientRecord&) for every record in list order. Read-only.   O(n)
    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* node = m_head; node != nullptr; node = node->next) {
            fn(node->record);
        }
    }

private:
    struct Node {
        RecipientRecord record;
        Node* next;
    };

    Node* m_head;
    Node* m_tail;
    int m_size;
};

}  // namespace task1

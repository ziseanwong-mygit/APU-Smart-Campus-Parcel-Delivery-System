// RecipientDirectory.cpp
// Purpose: implementation of the recipient directory (see RecipientDirectory.hpp).
#include "RecipientDirectory.hpp"

#include <fstream>

#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

constexpr int FIELD_COUNT = 5;   // recipientId,recipientName,studentOrStaffId,recipientType,contactEmail
const char* const HEADER_LINE = "recipientId,recipientName,studentOrStaffId,recipientType,contactEmail";

}  // namespace

RecipientDirectory::RecipientDirectory() : m_head(nullptr), m_tail(nullptr), m_size(0) {}

RecipientDirectory::~RecipientDirectory() {
    clear();
}

void RecipientDirectory::clear() {
    while (m_head != nullptr) {
        Node* next = m_head->next;
        delete m_head;
        m_head = next;
    }
    m_tail = nullptr;
    m_size = 0;
}

const RecipientRecord* RecipientDirectory::find(const string& recipientId) const {
    for (Node* node = m_head; node != nullptr; node = node->next) {
        if (equalsIgnoreCase(node->record.recipientId, recipientId)) {
            return &node->record;
        }
    }
    return nullptr;
}

OpResult RecipientDirectory::add(const RecipientRecord& input) {
    OpResult check = validateRecipientId(input.recipientId);
    if (!check.ok) {
        return check;
    }
    check = validateRecipientName(input.recipientName);
    if (!check.ok) {
        return check;
    }
    // Commas would break the CSV file (and quotes/control characters have no place in these fields).
    if (hasForbiddenChars(input.studentOrStaffId) || hasForbiddenChars(input.recipientType) ||
        hasForbiddenChars(input.contactEmail)) {
        return OpResult::fail("Invalid recipient: commas, double quotes and control characters are not allowed");
    }
    RecipientRecord record;
    record.recipientId = normalizeRecipientId(input.recipientId);
    record.recipientName = normalizeName(input.recipientName);
    record.studentOrStaffId = trim(input.studentOrStaffId);
    record.recipientType = trim(input.recipientType);
    record.contactEmail = trim(input.contactEmail);
    if (find(record.recipientId) != nullptr) {
        return OpResult::fail("Recipient " + record.recipientId + " is already in the directory");
    }
    Node* node = new Node{record, nullptr};
    if (m_tail == nullptr) {
        m_head = node;
    } else {
        m_tail->next = node;
    }
    m_tail = node;
    ++m_size;
    return OpResult::success();
}

OpResult RecipientDirectory::loadFromCsv(const string& path, int& loaded, int& skipped) {
    clear();
    loaded = 0;
    skipped = 0;
    ifstream file(path);
    if (!file) {
        return OpResult::success("No recipient file found; the directory is empty");
    }
    string line;
    string fields[FIELD_COUNT];
    while (getline(file, line)) {
        line = trim(line);   // also removes the '\r' of Windows line endings
        if (line.empty()) {
            continue;
        }
        if (splitOnComma(line, fields, FIELD_COUNT) != FIELD_COUNT) {
            ++skipped;
            continue;
        }
        if (equalsIgnoreCase(trim(fields[0]), "recipientId")) {
            continue;   // the header row
        }
        const RecipientRecord record = {fields[0], fields[1], fields[2], fields[3], fields[4]};
        if (add(record).ok) {
            ++loaded;
        } else {
            ++skipped;
        }
    }
    return OpResult::success();
}

OpResult RecipientDirectory::saveToCsv(const string& path) const {
    ofstream file(path);
    if (!file) {
        return OpResult::fail("Cannot write the recipient file: " + path);
    }
    file << HEADER_LINE << "\n";
    for (Node* node = m_head; node != nullptr; node = node->next) {
        const RecipientRecord& r = node->record;
        file << r.recipientId << ',' << r.recipientName << ',' << r.studentOrStaffId << ','
             << r.recipientType << ',' << r.contactEmail << "\n";
    }
    file.flush();
    if (!file) {
        return OpResult::fail("Writing the recipient file failed: " + path);
    }
    return OpResult::success();
}

}  // namespace task1

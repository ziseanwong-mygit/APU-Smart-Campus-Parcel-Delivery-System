// StatusRules.cpp - the status transition table. A 10 x 10 bool table [from][to] answers "is this change legal?" in O(1)
// and keeps the whole rule set readable in one place (fillTable) instead of scattered if/else chains.
#include "StatusRules.hpp"
using namespace std;

namespace task1 {

namespace {

// Order used when listing targets in messages (matches the wording of the DESIGN.md table).
const ParcelStatus TARGET_ORDER[] = {
    ParcelStatus::Pending, ParcelStatus::Processing, ParcelStatus::ReadyForCollection,
    ParcelStatus::OutForDelivery, ParcelStatus::Collected, ParcelStatus::Returned,
    ParcelStatus::OnHold, ParcelStatus::Cancelled, ParcelStatus::Missing};
const int TARGET_ORDER_COUNT = static_cast<int>(sizeof(TARGET_ORDER) / sizeof(TARGET_ORDER[0]));

class TransitionTable {
public:
    TransitionTable() {
        fillTable();
    }

    bool allowed(ParcelStatus from, ParcelStatus to) const {
        return m_allowed[static_cast<int>(from)][static_cast<int>(to)];
    }

private:
    void allow(ParcelStatus from, ParcelStatus to) {
        m_allowed[static_cast<int>(from)][static_cast<int>(to)] = true;
    }

    // One line per source status (DESIGN.md section 3). Final statuses have no line: nothing leaves them.
    void fillTable() {
        using S = ParcelStatus;
        // Received -> Pending / OnHold are only done by the sort step (enforced in the service).
        allow(S::Received, S::Pending);
        allow(S::Received, S::OnHold);
        allow(S::Received, S::Cancelled);
        allow(S::Received, S::Missing);

        allow(S::Pending, S::Processing);
        allow(S::Pending, S::OnHold);
        allow(S::Pending, S::Cancelled);
        allow(S::Pending, S::Missing);

        allow(S::Processing, S::ReadyForCollection);
        allow(S::Processing, S::OutForDelivery);
        allow(S::Processing, S::Returned);
        allow(S::Processing, S::OnHold);
        allow(S::Processing, S::Cancelled);
        allow(S::Processing, S::Missing);

        allow(S::OnHold, S::Pending);   // release from hold: the parcel is sorted again
        allow(S::OnHold, S::Returned);
        allow(S::OnHold, S::Cancelled);
        allow(S::OnHold, S::Missing);

        allow(S::ReadyForCollection, S::Collected);
        allow(S::ReadyForCollection, S::Returned);
        allow(S::ReadyForCollection, S::Cancelled);
        allow(S::ReadyForCollection, S::Missing);

        allow(S::OutForDelivery, S::Collected);   // "Collected" also means delivered to the recipient
        allow(S::OutForDelivery, S::Returned);
        allow(S::OutForDelivery, S::Cancelled);
        allow(S::OutForDelivery, S::Missing);
    }

    bool m_allowed[PARCEL_STATUS_COUNT][PARCEL_STATUS_COUNT] = {};
};

// Built once, on first use.
const TransitionTable& table() {
    static const TransitionTable instance;
    return instance;
}

}  // namespace

bool isTransitionAllowed(ParcelStatus from, ParcelStatus to) {
    return table().allowed(from, to);
}

bool isTerminal(ParcelStatus s) {
    return s == ParcelStatus::Collected || s == ParcelStatus::Returned ||
           s == ParcelStatus::Missing || s == ParcelStatus::Cancelled;
}

string allowedTargetsText(ParcelStatus from) {
    string text;
    for (int i = 0; i < TARGET_ORDER_COUNT; ++i) {
        if (isTransitionAllowed(from, TARGET_ORDER[i])) {
            if (!text.empty()) {
                text += ", ";
            }
            text += toDisplay(TARGET_ORDER[i]);
        }
    }
    return text.empty() ? "none (terminal)" : text;
}

}  // namespace task1

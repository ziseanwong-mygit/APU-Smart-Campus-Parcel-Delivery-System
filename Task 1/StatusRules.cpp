// StatusRules.cpp
// Purpose: the status transition table.
//
// Why a 2-D bool array? There are only 10 x 10 status pairs, so a table indexed by [from][to]
// answers "is this change legal?" in O(1) and the whole rule set can be read in one place
// (fillTable), instead of being scattered across if/else chains.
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
        for (int f = 0; f < PARCEL_STATUS_COUNT; ++f) {
            for (int t = 0; t < PARCEL_STATUS_COUNT; ++t) {
                m_allowed[f][t] = false;
            }
        }
        fillTable();
    }

    bool allowed(ParcelStatus from, ParcelStatus to) const {
        const int f = static_cast<int>(from);
        const int t = static_cast<int>(to);
        if (f < 0 || f >= PARCEL_STATUS_COUNT || t < 0 || t >= PARCEL_STATUS_COUNT) {
            return false;
        }
        return m_allowed[f][t];
    }

private:
    void allow(ParcelStatus from, ParcelStatus to) {
        m_allowed[static_cast<int>(from)][static_cast<int>(to)] = true;
    }

    // One line per source status, exactly as in DESIGN.md section 3.
    // Terminal statuses (Collected, Returned, Missing, Cancelled) have no line: nothing leaves them.
    void fillTable() {
        using S = ParcelStatus;
        // Received -> Pending / OnHold are only done by the sort step (enforced in the service, Phase 7).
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

    bool m_allowed[PARCEL_STATUS_COUNT][PARCEL_STATUS_COUNT];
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

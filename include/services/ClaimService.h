#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

#include "include/models/Claim.h"
#include "include/utils/Utils.h"

using namespace std;

class ClaimService {
    vector<Claim> claims_;
    int counter_ = 0;

    string nextId() {
        ostringstream oss;
        oss << "C" << setfill('0') << setw(3) << ++counter_;
        return oss.str();
    }

public:
    public:
    string submitClaim(const string& itemId,
                       const string& claimantName,
                       const string& claimantContact,
                       const string& proofDescription,
                       const string& claimDate,
                       const string& claimantId     = "anonymous",
                       const string& proofImagePath = "") {
        string id = nextId();
        claims_.push_back(Claim(id, itemId, claimantName,
                                claimantContact, proofDescription, claimDate,
                                claimantId, proofImagePath));
        return id;
    }

    bool hasActiveClaim(const string& itemId) const {
        for (const auto& c : claims_) {
            if (c.getItemId() == itemId &&
                (c.getStatus() == ClaimStatus::PENDING ||
                 c.getStatus() == ClaimStatus::VERIFIED))
                return true;
        }
        return false;
    }

    bool hasClaimantActiveClaim(const string& itemId, const string& claimantId) const {
        for (const auto& c : claims_) {
            if (c.getItemId() == itemId &&
                c.getClaimantId() == claimantId &&
                (c.getStatus() == ClaimStatus::PENDING ||
                 c.getStatus() == ClaimStatus::VERIFIED))
                return true;
        }
        return false;
    }

    Claim* findById(const string& claimId) {
        for (auto& c : claims_)
            if (c.getId() == claimId) return &c;
        return nullptr;
    }
        Claim* findByToken(const string& token) {
        for (auto& c : claims_)
            if (c.getHandoverToken() == token) return &c;
        return nullptr;
    }

    int pendingCount() const {
        int count = 0;
        for (const auto& c : claims_)
            if (c.getStatus() == ClaimStatus::PENDING) count++;
        return count;
    }

    void displayAll() const {
        Utils::printHeader("ALL CLAIMS");
        if (claims_.empty()) {
            cout << "  No claims submitted yet.\n";
            Utils::printLine();
            return;
        }
        for (const auto& c : claims_) {
            Utils::printLine();
            cout << "  Claim ID     : " << c.getId()               << '\n';
            cout << "  Item ID      : " << c.getItemId()           << '\n';
            cout << "  Claimant     : " << c.getClaimantName()     << '\n';
            cout << "  Contact      : " << c.getClaimantContact()  << '\n';
            cout << "  Proof        : " << c.getProofDescription() << '\n';
            cout << "  Date         : " << c.getClaimDate()        << '\n';
            cout << "  Status       : " << c.getStatus()           << '\n';
        }
        Utils::printLine();
        cout << "  Total: " << claims_.size()
             << "  |  Pending: " << pendingCount() << '\n';
        Utils::printLine();
    }

    void displayPending() const {
        Utils::printHeader("PENDING CLAIMS (awaiting review)");
        int shown = 0;
        for (const auto& c : claims_) {
            if (c.getStatus() != ClaimStatus::PENDING) continue;
            Utils::printLine();
            cout << "  Claim ID     : " << c.getId()               << '\n';
            cout << "  Item ID      : " << c.getItemId()           << '\n';
            cout << "  Claimant     : " << c.getClaimantName()     << '\n';
            cout << "  Contact      : " << c.getClaimantContact()  << '\n';
            cout << "  Proof        : " << c.getProofDescription() << '\n';
            cout << "  Date         : " << c.getClaimDate()        << '\n';
            shown++;
        }
        if (shown == 0) {
            cout << "  No pending claims to review.\n";
        }
        Utils::printLine();
    }

    void displayVerified() const {
        Utils::printHeader("VERIFIED CLAIMS (awaiting collection)");
        int shown = 0;
        for (const auto& c : claims_) {
            if (c.getStatus() != ClaimStatus::VERIFIED) continue;
            Utils::printLine();
            cout << "  Claim ID     : " << c.getId()               << '\n';
            cout << "  Item ID      : " << c.getItemId()           << '\n';
            cout << "  Claimant     : " << c.getClaimantName()     << '\n';
            cout << "  Contact      : " << c.getClaimantContact()  << '\n';
            shown++;
        }
        if (shown == 0) {
            cout << "  No verified claims awaiting collection.\n";
        }
        Utils::printLine();
    }

    size_t totalClaims() const { return claims_.size(); }

    // ---- Persistence support (Milestone 6) ----
    void addClaim(Claim c) {
        claims_.push_back(std::move(c));
    }

    void setCounter(int c) { counter_ = c; }
    int getCounter() const { return counter_; }

    const vector<Claim>& getAll() const { return claims_; }
};
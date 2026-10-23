// ============================================================
//  TraceBack — Smart Campus Lost & Found Recovery System
//  Milestone 6: File Persistence + Item Deletion
//  Standard : C++17
//  Compiler : clang++ -std=c++17 -Wall -Wextra -I. -o traceback main2.cpp
// ============================================================

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <algorithm>
#include <cmath>
#include <set>
#include <fstream>

#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/models/Notification.h"
#include "include/models/Claim.h"
#include "include/utils/Utils.h"


using namespace std;


// ============================================================
//  SECTION 1 — UTILITY HELPERS
// ============================================================
namespace Utils {

    string trim(const string& s) {
        int start = 0;
        while (start < (int)s.size() && isspace((unsigned char)s[start]))
            start++;
        int end = (int)s.size() - 1;
        while (end >= start && isspace((unsigned char)s[end]))
            end--;
        if (start > end) return "";
        return s.substr(start, end - start + 1);
    }

    void safeLine(string& out) {
        if (!getline(cin, out)) {
            cout << "\n  [!] Input stream closed. Exiting.\n";
            exit(1);
        }
        out = trim(out);
    }

    string readNonEmpty(const string& prompt) {
        string value;
        while (true) {
            cout << prompt;
            safeLine(value);
            if (!value.empty()) return value;
            cout << "  [!] This field cannot be empty. Please try again.\n";
        }
    }

    int readInt(const string& prompt, int minVal, int maxVal) {
        while (true) {
            cout << prompt;
            string line;
            safeLine(line);
            if (line.empty()) {
                cout << "  [!] Please enter a number between "
                     << minVal << " and " << maxVal << ".\n";
                continue;
            }
            try {
                size_t consumed = 0;
                int val = stoi(line, &consumed);
                if (consumed != line.size())
                    throw invalid_argument("trailing chars");
                if (val < minVal || val > maxVal) {
                    cout << "  [!] Choice must be " << minVal
                         << " - " << maxVal << ". Try again.\n";
                    continue;
                }
                return val;
            } catch (...) {
                cout << "  [!] \"" << line
                     << "\" is not a valid number. Try again.\n";
            }
        }
    }

    bool isValidDate(const string& d) {
        if (d.size() != 10) return false;
        if (d[4] != '-' || d[7] != '-') return false;
        for (int i = 0; i < 10; i++) {
            if (i == 4 || i == 7) continue;
            if (!isdigit((unsigned char)d[i])) return false;
        }
        int year  = stoi(d.substr(0, 4));
        int month = stoi(d.substr(5, 2));
        int day   = stoi(d.substr(8, 2));
        return year >= 2000 && month >= 1 && month <= 12
                            && day   >= 1 && day   <= 31;
    }

    string readDate(const string& prompt) {
        while (true) {
            cout << prompt;
            string d;
            safeLine(d);
            if (isValidDate(d)) return d;
            cout << "  [!] Invalid date. Use YYYY-MM-DD (e.g., 2026-10-10).\n";
        }
    }

    void printLine(char ch = '-', int width = 62) {
        cout << string(width, ch) << '\n';
    }
    void printHeader(const string& title) {
        cout << '\n';
        printLine('=');
        cout << "  " << title << '\n';
        printLine('=');
    }
    void printSuccess(const string& msg) { cout << "\n  [OK]  " << msg << '\n'; }
    void printError  (const string& msg) { cout << "\n  [ERR] " << msg << '\n'; }

} // namespace Utils


// ============================================================
//  SECTION 2 — CORE SYSTEM: TraceBackSystem
// ============================================================
class TraceBackSystem {
    vector<unique_ptr<Item>> items_;
    int lostCounter_  = 0;
    int foundCounter_ = 0;

    string nextLostId() {
        ostringstream oss;
        oss << "L" << setfill('0') << setw(3) << ++lostCounter_;
        return oss.str();
    }
    string nextFoundId() {
        ostringstream oss;
        oss << "F" << setfill('0') << setw(3) << ++foundCounter_;
        return oss.str();
    }

    template <typename Predicate>
    void displayFiltered(const string& title, Predicate pred) const {
        Utils::printHeader(title);
        int shown = 0;
        for (const auto& item : items_) {
            if (pred(*item)) { item->display(); shown++; }
        }
        Utils::printLine();
        cout << (shown == 0 ? "  No records match this filter.\n"
                            : "  Showing " + to_string(shown) + " item(s).\n");
        Utils::printLine();
    }

public:
    string reportLostItem(const string& name, const string& category,
                          const string& color, const string& description,
                          const string& location, const string& reportDate,
                          const string& lastSeenDate) {
        string id = nextLostId();
        items_.push_back(make_unique<LostItem>(
            id, name, category, color, description,
            location, reportDate, lastSeenDate));
        return id;
    }

    string reportFoundItem(const string& name, const string& category,
                           const string& color, const string& description,
                           const string& location, const string& reportDate,
                           const string& storageLocation) {
        string id = nextFoundId();
        items_.push_back(make_unique<FoundItem>(
            id, name, category, color, description,
            location, reportDate, storageLocation));
        return id;
    }

    void displayAllItems()   const { displayFiltered("ALL ITEMS",   [](const Item&)  { return true; }); }
    void displayLostItems()  const { displayFiltered("LOST ITEMS",  [](const Item& i){ return i.getType() == "LOST"; }); }
    void displayFoundItems() const { displayFiltered("FOUND ITEMS", [](const Item& i){ return i.getType() == "FOUND"; }); }

    void searchById(const string& id) const {
        Utils::printHeader("SEARCH RESULT — ID: " + id);
        for (const auto& item : items_) {
            if (item->getId() == id) {
                item->display();
                Utils::printLine();
                return;
            }
        }
        cout << "  No item found with ID \"" << id << "\".\n";
        cout << "  Remember: IDs are case-sensitive (e.g., L001, F002).\n";
        Utils::printLine();
    }

    vector<const Item*> getItemsByType(const string& type) const {
        vector<const Item*> result;
        for (const auto& item : items_)
            if (item->getType() == type)
                result.push_back(item.get());
        return result;
    }

    const Item* findById(const string& id) const {
        for (const auto& item : items_)
            if (item->getId() == id) return item.get();
        return nullptr;
    }

    bool updateItemStatus(const string& id, const string& newStatus) {
        for (auto& item : items_) {
            if (item->getId() == id) {
                try   { item->setStatus(newStatus); return true; }
                catch (const invalid_argument& ex) {
                    Utils::printError(ex.what()); return false;
                }
            }
        }
        return false;
    }

    // ---- DELETE ITEM FEATURE ----
    // Finds item by ID and permanently removes it from the vector
        bool deleteItem(const string& id) {
        auto it = find_if(items_.begin(), items_.end(),
                          [&id](const auto& item) {
                              return item->getId() == id;
                          });
        if (it != items_.end()) {
            items_.erase(it);
            return true;
        }
        return false;
    }

    size_t totalItems()  const { return items_.size(); }
    int    lostCount()   const { return lostCounter_; }
    int    foundCount()  const { return foundCounter_; }

    // ---- Persistence support (Milestone 6) ----
    void loadItem(unique_ptr<Item> item) {
        items_.push_back(std::move(item));
    }

    void setCounters(int lost, int found) {
        lostCounter_  = lost;
        foundCounter_ = found;
    }

    const vector<unique_ptr<Item>>& getItems() const {
        return items_;
    }
};


// ============================================================
//  SECTION 3 — MATCH RESULT
// ============================================================
struct MatchResult {
    string         candidateId;
    int            score;
    vector<string> reasons;

    string reasonSummary() const {
        string out;
        for (size_t i = 0; i < reasons.size(); i++) {
            out += "    + " + reasons[i];
            if (i + 1 < reasons.size()) out += '\n';
        }
        return out;
    }
};


// ============================================================
//  SECTION 4 — MATCHING STRATEGY (abstract)
// ============================================================
class MatchingStrategy {
public:
    virtual ~MatchingStrategy() = default;
    virtual MatchResult score(const Item& query,
                              const Item& candidate) const = 0;
};


// ============================================================
//  SECTION 5 — WEIGHTED MATCHING STRATEGY
// ============================================================
class WeightedMatchingStrategy : public MatchingStrategy {
public:
    static constexpr int HIGH_CONFIDENCE_THRESHOLD = 60;
    static constexpr int REVIEW_THRESHOLD          = 30;

private:
    static string toLower(const string& s) {
        string r = s;
        transform(r.begin(), r.end(), r.begin(),
                  [](unsigned char c){ return tolower(c); });
        return r;
    }

    static vector<string> splitWords(const string& s) {
        vector<string> words;
        string cur;
        for (unsigned char ch : s) {
            if (isalnum(ch)) {
                cur += tolower(ch);
            } else if (!cur.empty()) {
                words.push_back(cur);
                cur.clear();
            }
        }
        if (!cur.empty()) words.push_back(cur);
        return words;
    }

    static bool isStopWord(const string& w) {
        static const vector<string> stops = {
            "a","an","the","in","at","of","and","or",
            "with","on","to","for","is","was","it",
            "found","lost","item","near","by","from"
        };
        for (const auto& s : stops) if (s == w) return true;
        return false;
    }

    static vector<string> filterStops(const vector<string>& words) {
        vector<string> out;
        for (const auto& w : words)
            if (!isStopWord(w)) out.push_back(w);
        return out;
    }

    static double wordOverlap(const string& a, const string& b) {
        auto wa = filterStops(splitWords(a));
        auto wb = filterStops(splitWords(b));
        if (wa.empty() && wb.empty()) return 0.0;
        int shared = 0;
        for (const auto& w : wa)
            for (const auto& x : wb)
                if (w == x) { shared++; break; }
        int unionSize = (int)(wa.size() + wb.size()) - shared;
        if (unionSize == 0) return 0.0;
        return (double)shared / unionSize;
    }

    static int dateToDays(const string& d) {
        if (!Utils::isValidDate(d)) return -1;
        int y = stoi(d.substr(0, 4));
        int m = stoi(d.substr(5, 2));
        int day = stoi(d.substr(8, 2));
        return y * 365 + m * 30 + day;
    }

public:
    MatchResult score(const Item& query, const Item& candidate) const override {
        MatchResult result;
        result.candidateId = candidate.getId();
        result.score       = 0;

        if (toLower(query.getCategory()) == toLower(candidate.getCategory())) {
            result.score += 30;
            result.reasons.push_back("Category match: " + candidate.getCategory() + " (+30)");
        }
        {
            double sim = wordOverlap(query.getName(), candidate.getName());
            int pts = (int)(sim * 25);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Name similarity: " + to_string((int)(sim*100)) +
                    "% overlap (+" + to_string(pts) + ")");
            }
        }
        if (toLower(query.getColor()) == toLower(candidate.getColor())) {
            result.score += 20;
            result.reasons.push_back("Color match: " + candidate.getColor() + " (+20)");
        }
        {
            double sim = wordOverlap(query.getDescription(), candidate.getDescription());
            int pts = (int)(sim * 15);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Description overlap: " + to_string((int)(sim*100)) +
                    "% (+" + to_string(pts) + ")");
            }
        }
        {
            double sim = wordOverlap(query.getLocation(), candidate.getLocation());
            int pts = (int)(sim * 10);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Location overlap: " + to_string((int)(sim*100)) +
                    "% (+" + to_string(pts) + ")");
            }
        }
        {
            string qDate = query.getReportDate();
            string cDate = candidate.getReportDate();
            const LostItem* lq = dynamic_cast<const LostItem*>(&query);
            if (lq && Utils::isValidDate(lq->getLastSeenDate()))
                qDate = lq->getLastSeenDate();
            const LostItem* lc = dynamic_cast<const LostItem*>(&candidate);
            if (lc && Utils::isValidDate(lc->getLastSeenDate()))
                cDate = lc->getLastSeenDate();
            int dq = dateToDays(qDate);
            int dc = dateToDays(cDate);
            if (dq >= 0 && dc >= 0) {
                int diff  = abs(dq - dc);
                int bonus = (diff <= 7) ? max(0, 5 - diff) : 0;
                if (bonus > 0) {
                    result.score += bonus;
                    result.reasons.push_back("Date proximity: " + to_string(diff) +
                        " day(s) apart (+" + to_string(bonus) + " bonus)");
                }
            }
        }
        result.score = min(100, max(0, result.score));
        return result;
    }
};


// ============================================================
//  SECTION 6 — MATCHING ENGINE
// ============================================================
class MatchingEngine {
    const MatchingStrategy* strategy_;
public:
    explicit MatchingEngine(const MatchingStrategy* strategy)
        : strategy_(strategy) {}

    vector<MatchResult> findMatches(const Item& query,
                                    const TraceBackSystem& system) const {
        string oppositeType = (query.getType() == "LOST") ? "FOUND" : "LOST";
        vector<const Item*> candidates = system.getItemsByType(oppositeType);
        vector<MatchResult> results;
        for (const Item* candidate : candidates) {
            if (candidate->getId() == query.getId()) continue;
            MatchResult r = strategy_->score(query, *candidate);
            if (r.score >= WeightedMatchingStrategy::REVIEW_THRESHOLD)
                results.push_back(r);
        }
        sort(results.begin(), results.end(),
             [](const MatchResult& a, const MatchResult& b){
                 return a.score > b.score;
             });
        return results;
    }
};


// ============================================================
//  SECTION 7 — NOTIFICATION SERVICE
// ============================================================
class NotificationService {
    vector<Notification> notifications_;
    set<string> notifiedPairs_;
    int counter_ = 0;

    string nextId() {
        ostringstream oss;
        oss << "N" << setfill('0') << setw(3) << ++counter_;
        return oss.str();
    }

    string pairKey(const string& a, const string& b) const {
        return (a < b) ? (a + "-" + b) : (b + "-" + a);
    }

public:
    int generateNotifications(const string& newItemId,
                              const vector<MatchResult>& matches) {
        int created = 0;
        for (const auto& match : matches) {
            string key = pairKey(newItemId, match.candidateId);
            if (notifiedPairs_.count(key)) continue;
            string confidence = (match.score >= WeightedMatchingStrategy::HIGH_CONFIDENCE_THRESHOLD)
                                ? "STRONG" : "Possible";
            string msg = confidence + " match! Item " + newItemId +
                         " may match " + match.candidateId +
                         " (score: " + to_string(match.score) + "/100)";
            notifications_.push_back(
                Notification(nextId(), msg, newItemId,
                             match.candidateId, match.score));
            notifiedPairs_.insert(key);
            created++;
        }
        return created;
    }

    int unreadCount() const {
        int count = 0;
        for (const auto& n : notifications_)
            if (!n.isRead()) count++;
        return count;
    }

    void viewAndMarkRead() {
        Utils::printHeader("NOTIFICATIONS");
        if (notifications_.empty()) {
            cout << "  No notifications yet.\n";
            Utils::printLine();
            return;
        }
        cout << "  Total: " << notifications_.size()
             << "  |  Unread: " << unreadCount() << "\n";
        Utils::printLine();
        for (int i = (int)notifications_.size() - 1; i >= 0; i--) {
            const auto& n = notifications_[i];
            string readTag = n.isRead() ? "  [READ]  " : "  [NEW]   ";
            cout << readTag << n.getId() << "  |  " << n.getMessage() << '\n';
        }
        Utils::printLine();
        for (auto& n : notifications_) n.markAsRead();
        cout << "  All notifications marked as read.\n";
        Utils::printLine();
    }

    // ---- Persistence support (Milestone 6) ----
    void addNotification(Notification n) {
        notifications_.push_back(std::move(n));
    }

    void addNotifiedPair(const string& key) {
        notifiedPairs_.insert(key);
    }

    void setCounter(int c) { counter_ = c; }
    int getCounter() const { return counter_; }

    const vector<Notification>& getAll() const { return notifications_; }
    const set<string>& getNotifiedPairs() const { return notifiedPairs_; }
};


// ============================================================
//  SECTION 8 — CLAIM SERVICE
// ============================================================
class ClaimService {
    vector<Claim> claims_;
    int counter_ = 0;

    string nextId() {
        ostringstream oss;
        oss << "C" << setfill('0') << setw(3) << ++counter_;
        return oss.str();
    }

public:
    string submitClaim(const string& itemId,
                       const string& claimantName,
                       const string& claimantContact,
                       const string& proofDescription,
                       const string& claimDate) {
        string id = nextId();
        claims_.push_back(Claim(id, itemId, claimantName,
                                claimantContact, proofDescription, claimDate));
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

    Claim* findById(const string& claimId) {
        for (auto& c : claims_)
            if (c.getId() == claimId) return &c;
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


// ============================================================
//  FileManager Include AFTER system classes are defined
// ============================================================
#include "include/services/FileManager.h"


// ============================================================
//  SECTION 8.5 — FILE MANAGER IMPLEMENTATIONS
// ============================================================

// ---- SAVE ITEMS ----
void FileManager::saveItems(const TraceBackSystem& system) {
    ofstream file(DATA_DIR + "/items.csv");
    if (!file.is_open()) {
        cerr << "  [ERR] Could not open data/items.csv for writing.\n";
        return;
    }

    file << "type,id,name,category,color,description,location,reportDate,status,extraField\n";

    for (const auto& item : system.getItems()) {
        string type = item->getType();
        string extra;

        if (type == "LOST") {
            const LostItem* lost = dynamic_cast<const LostItem*>(item.get());
            if (lost) extra = lost->getLastSeenDate();
        } else {
            const FoundItem* found = dynamic_cast<const FoundItem*>(item.get());
            if (found) extra = found->getStorageLocation();
        }

        file << escapeCSV(type)                  << ","
             << escapeCSV(item->getId())          << ","
             << escapeCSV(item->getName())        << ","
             << escapeCSV(item->getCategory())    << ","
             << escapeCSV(item->getColor())       << ","
             << escapeCSV(item->getDescription()) << ","
             << escapeCSV(item->getLocation())    << ","
             << escapeCSV(item->getReportDate())  << ","
             << escapeCSV(item->getStatus())      << ","
             << escapeCSV(extra)                  << "\n";
    }
}

// ---- LOAD ITEMS ----
void FileManager::loadItems(TraceBackSystem& system) {
    ifstream file(DATA_DIR + "/items.csv");
    if (!file.is_open()) return;

    string line;
    getline(file, line);  // Skip header

    int loaded = 0;
    while (getline(file, line)) {
        if (line.empty()) continue;

        vector<string> fields = parseCSVLine(line);
        if (fields.size() < 10) continue;

        string type       = fields[0];
        string id         = fields[1];
        string name       = fields[2];
        string category   = fields[3];
        string color      = fields[4];
        string desc       = fields[5];
        string location   = fields[6];
        string reportDate = fields[7];
        string status     = fields[8];
        string extra      = fields[9];

        try {
            if (type == "LOST") {
                auto item = make_unique<LostItem>(
                    id, name, category, color, desc,
                    location, reportDate, extra);
                if (status != ItemStatus::ACTIVE) {
                    item->setStatus(status);
                }
                system.loadItem(std::move(item));
            } else if (type == "FOUND") {
                auto item = make_unique<FoundItem>(
                    id, name, category, color, desc,
                    location, reportDate, extra);
                if (status != ItemStatus::ACTIVE) {
                    item->setStatus(status);
                }
                system.loadItem(std::move(item));
            }
            loaded++;
        } catch (...) {}
    }

    if (loaded > 0)
        cout << "  [LOAD] " << loaded << " item(s) loaded from data/items.csv\n";
}

// ---- SAVE CLAIMS ----
void FileManager::saveClaims(const ClaimService& claimService) {
    ofstream file(DATA_DIR + "/claims.csv");
    if (!file.is_open()) return;

    file << "id,itemId,claimantName,claimantContact,proofDescription,claimDate,status\n";

    for (const auto& c : claimService.getAll()) {
        file << escapeCSV(c.getId())               << ","
             << escapeCSV(c.getItemId())           << ","
             << escapeCSV(c.getClaimantName())     << ","
             << escapeCSV(c.getClaimantContact())  << ","
             << escapeCSV(c.getProofDescription()) << ","
             << escapeCSV(c.getClaimDate())        << ","
             << escapeCSV(c.getStatus())           << "\n";
    }
}

// ---- LOAD CLAIMS ----
void FileManager::loadClaims(ClaimService& claimService) {
    ifstream file(DATA_DIR + "/claims.csv");
    if (!file.is_open()) return;

    string line;
    getline(file, line);

    int loaded = 0;
    while (getline(file, line)) {
        if (line.empty()) continue;

        vector<string> fields = parseCSVLine(line);
        if (fields.size() < 7) continue;

        try {
            Claim claim(fields[0], fields[1], fields[2],
                        fields[3], fields[4], fields[5]);
            claim.forceStatus(fields[6]);
            claimService.addClaim(std::move(claim));
            loaded++;
        } catch (...) {}
    }

    if (loaded > 0)
        cout << "  [LOAD] " << loaded << " claim(s) loaded from data/claims.csv\n";
}

// ---- SAVE NOTIFICATIONS ----
void FileManager::saveNotifications(const NotificationService& notifService) {
    ofstream file(DATA_DIR + "/notifications.csv");
    if (!file.is_open()) return;

    file << "id,message,queryItemId,matchedItemId,score,isRead\n";

    for (const auto& n : notifService.getAll()) {
        file << escapeCSV(n.getId())            << ","
             << escapeCSV(n.getMessage())       << ","
             << escapeCSV(n.getQueryItemId())   << ","
             << escapeCSV(n.getMatchedItemId()) << ","
             << n.getScore()                    << ","
             << (n.isRead() ? "1" : "0")        << "\n";
    }

    ofstream pairsFile(DATA_DIR + "/notified_pairs.csv");
    if (pairsFile.is_open()) {
        pairsFile << "pairKey\n";
        for (const auto& key : notifService.getNotifiedPairs()) {
            pairsFile << escapeCSV(key) << "\n";
        }
    }
}

// ---- LOAD NOTIFICATIONS ----
void FileManager::loadNotifications(NotificationService& notifService) {
    ifstream file(DATA_DIR + "/notifications.csv");
    if (file.is_open()) {
        string line;
        getline(file, line);

        int loaded = 0;
        while (getline(file, line)) {
            if (line.empty()) continue;

            vector<string> fields = parseCSVLine(line);
            if (fields.size() < 6) continue;

            try {
                int score = safeStoi(fields[4]);
                Notification n(fields[0], fields[1], fields[2],
                               fields[3], score);
                if (fields[5] == "1") n.markAsRead();
                notifService.addNotification(std::move(n));
                loaded++;
            } catch (...) {}
        }

        if (loaded > 0)
            cout << "  [LOAD] " << loaded << " notification(s) loaded from data/notifications.csv\n";
    }

    ifstream pairsFile(DATA_DIR + "/notified_pairs.csv");
    if (pairsFile.is_open()) {
        string line;
        getline(pairsFile, line);

        while (getline(pairsFile, line)) {
            if (line.empty()) continue;
            vector<string> fields = parseCSVLine(line);
            if (!fields.empty()) {
                notifService.addNotifiedPair(fields[0]);
            }
        }
    }
}

// ---- SAVE COUNTERS ----
void FileManager::saveCounters(const TraceBackSystem& system,
                                const NotificationService& notifService,
                                const ClaimService& claimService) {
    ofstream file(DATA_DIR + "/counters.csv");
    if (!file.is_open()) return;

    file << "lostCounter,foundCounter,notifCounter,claimCounter\n";
    file << system.lostCount()       << ","
         << system.foundCount()      << ","
         << notifService.getCounter() << ","
         << claimService.getCounter() << "\n";
}

// ---- LOAD COUNTERS ----
void FileManager::loadCounters(TraceBackSystem& system,
                                NotificationService& notifService,
                                ClaimService& claimService) {
    ifstream file(DATA_DIR + "/counters.csv");
    if (!file.is_open()) return;

    string line;
    getline(file, line);

    if (getline(file, line)) {
        vector<string> fields = parseCSVLine(line);
        if (fields.size() >= 4) {
            system.setCounters(safeStoi(fields[0]), safeStoi(fields[1]));
            notifService.setCounter(safeStoi(fields[2]));
            claimService.setCounter(safeStoi(fields[3]));
        }
    }
}


// ============================================================
//  SECTION 9 — MENU HANDLERS
// ============================================================
void printCategories() {
    cout << "  Suggested categories:\n"
         << "    Electronics  |  Books      |  Clothing   |  Stationery\n"
         << "    ID/Cards     |  Accessories|  Bags       |  Other\n\n";
}

void handleReportLost(TraceBackSystem& sys,
                      const MatchingEngine& engine,
                      NotificationService& notifService) {
    Utils::printHeader("REPORT LOST ITEM");
    printCategories();
    string name     = Utils::readNonEmpty("  Item name       : ");
    string category = Utils::readNonEmpty("  Category        : ");
    string color    = Utils::readNonEmpty("  Color           : ");
    string desc     = Utils::readNonEmpty("  Description     : ");
    string location = Utils::readNonEmpty("  Last known loc  : ");
    string repDate  = Utils::readDate    ("  Report date     (YYYY-MM-DD): ");
    string seenDate = Utils::readDate    ("  Last seen date  (YYYY-MM-DD): ");

    string id = sys.reportLostItem(name, category, color, desc,
                                   location, repDate, seenDate);
    Utils::printSuccess("Lost item reported. Assigned ID: " + id);

    const Item* newItem = sys.findById(id);
    if (newItem) {
        vector<MatchResult> matches = engine.findMatches(*newItem, sys);
        int count = notifService.generateNotifications(id, matches);
        if (count > 0)
            cout << "\n  [!] " << count << " potential match(es) found!\n"
                 << "      Check Notifications (option 8) for details.\n";
    }
}

void handleReportFound(TraceBackSystem& sys,
                       const MatchingEngine& engine,
                       NotificationService& notifService) {
    Utils::printHeader("REPORT FOUND ITEM");
    printCategories();
    string name     = Utils::readNonEmpty("  Item name           : ");
    string category = Utils::readNonEmpty("  Category            : ");
    string color    = Utils::readNonEmpty("  Color               : ");
    string desc     = Utils::readNonEmpty("  Description         : ");
    string location = Utils::readNonEmpty("  Where item was found: ");
    string repDate  = Utils::readDate    ("  Report date         (YYYY-MM-DD): ");
    string storage  = Utils::readNonEmpty("  Storage location    : ");

    string id = sys.reportFoundItem(name, category, color, desc,
                                    location, repDate, storage);
    Utils::printSuccess("Found item reported. Assigned ID: " + id);

    const Item* newItem = sys.findById(id);
    if (newItem) {
        vector<MatchResult> matches = engine.findMatches(*newItem, sys);
        int count = notifService.generateNotifications(id, matches);
        if (count > 0)
            cout << "\n  [!] " << count << " potential match(es) found!\n"
                 << "      Check Notifications (option 8) for details.\n";
    }
}

void handleSearchById(const TraceBackSystem& sys) {
    Utils::printHeader("SEARCH ITEM BY ID");
    string id = Utils::readNonEmpty("  Enter ID (e.g., L001 or F002): ");
    sys.searchById(id);
}

void displayMatchResult(int rank, const MatchResult& r,
                        const TraceBackSystem& sys) {
    const Item* candidate = sys.findById(r.candidateId);
    if (!candidate) return;
    string confidence = (r.score >= WeightedMatchingStrategy::HIGH_CONFIDENCE_THRESHOLD)
                        ? "STRONG MATCH" : "POSSIBLE MATCH — review needed";
    Utils::printLine();
    cout << "  Rank #" << rank << "  [" << confidence
         << "]  Score: " << r.score << "/100\n";
    Utils::printLine('-', 62);
    cout << "  Candidate ID   : " << candidate->getId()          << '\n';
    cout << "  Type           : " << candidate->getType()        << '\n';
    cout << "  Name           : " << candidate->getName()        << '\n';
    cout << "  Category       : " << candidate->getCategory()    << '\n';
    cout << "  Color          : " << candidate->getColor()       << '\n';
    cout << "  Location       : " << candidate->getLocation()    << '\n';
    cout << "  Report Date    : " << candidate->getReportDate()  << '\n';
    cout << "  Description    : " << candidate->getDescription() << '\n';
    cout << "  Match Reasons  :\n";
    cout << (r.reasons.empty() ? "    (no specific signals matched)\n"
                               : r.reasonSummary() + "\n");
}

void handleFindMatches(const TraceBackSystem& sys,
                       const MatchingEngine&  engine) {
    Utils::printHeader("FIND MATCHING ITEMS");
    string id = Utils::readNonEmpty("  Enter Item ID to find matches for: ");
    const Item* query = sys.findById(id);
    if (!query) {
        cout << "  [!] No item found with ID \"" << id << "\".\n";
        Utils::printLine();
        return;
    }
    cout << "\n  Searching matches for:\n";
    query->display();
    vector<MatchResult> matches = engine.findMatches(*query, sys);
    Utils::printHeader("MATCH RESULTS — " + id);
    if (matches.empty()) {
        cout << "  No candidates found above the minimum score threshold.\n";
        cout << "  (Minimum score required: "
             << WeightedMatchingStrategy::REVIEW_THRESHOLD << "/100)\n";
    } else {
        cout << "  Found " << matches.size() << " candidate(s), best first.\n";
        cout << "  Strong match : score >= "
             << WeightedMatchingStrategy::HIGH_CONFIDENCE_THRESHOLD << "\n";
        cout << "  Score = similarity only. NOT proof of ownership.\n";
        int rank = 1;
        for (const auto& r : matches)
            displayMatchResult(rank++, r, sys);
    }
    Utils::printLine();
}

// ---- Submit a claim ----
void handleSubmitClaim(const TraceBackSystem& sys,
                       ClaimService& claimService) {
    Utils::printHeader("SUBMIT OWNERSHIP CLAIM");

    string itemId = Utils::readNonEmpty("  Item ID to claim (e.g., F001): ");

    const Item* item = sys.findById(itemId);
    if (!item) {
        Utils::printError("No item found with ID \"" + itemId + "\".");
        return;
    }

    cout << "\n  You are claiming this item:\n";
    item->display();

    if (item->getStatus() != ItemStatus::ACTIVE) {
        Utils::printError("This item is already " + item->getStatus() +
                          ". Cannot submit a new claim.");
        return;
    }

    if (claimService.hasActiveClaim(itemId)) {
        Utils::printError("This item already has an active claim. "
                          "Please wait for admin review.");
        return;
    }

    cout << "\n  Please provide your details:\n";
    string name    = Utils::readNonEmpty("  Your name        : ");
    string contact = Utils::readNonEmpty("  Contact (email)  : ");
    string proof   = Utils::readNonEmpty("  Proof of ownership\n"
                                         "  (describe something only the owner would know):\n"
                                         "  > ");
    string date    = Utils::readDate    ("  Today's date     (YYYY-MM-DD): ");

    string claimId = claimService.submitClaim(itemId, name, contact, proof, date);
    Utils::printSuccess("Claim submitted! Claim ID: " + claimId);
    cout << "  Status: PENDING — an admin will review your claim.\n";
}

// ---- Admin review claims ----
void handleReviewClaims(TraceBackSystem& sys,
                        ClaimService& claimService) {
    Utils::printHeader("ADMIN: REVIEW CLAIMS");
    cout << "  1. View all claims\n";
    cout << "  2. Review a pending claim (verify/reject)\n";
    cout << "  3. Complete a verified claim (mark item recovered)\n";
    cout << "  0. Back to main menu\n";
    Utils::printLine();

    int sub = Utils::readInt("  Admin choice: ", 0, 3);

    switch (sub) {
        case 0: return;

        case 1:
            claimService.displayAll();
            break;

        case 2: {
            claimService.displayPending();
            if (claimService.pendingCount() == 0) return;

            string claimId = Utils::readNonEmpty("  Enter Claim ID to review (e.g., C001): ");
            Claim* claim = claimService.findById(claimId);
            if (!claim) {
                Utils::printError("Claim \"" + claimId + "\" not found.");
                return;
            }
            if (claim->getStatus() != ClaimStatus::PENDING) {
                Utils::printError("Claim " + claimId + " is not pending (status: "
                                  + claim->getStatus() + ").");
                return;
            }

            Utils::printHeader("REVIEWING CLAIM: " + claimId);
            cout << "  Claimant  : " << claim->getClaimantName()     << '\n';
            cout << "  Contact   : " << claim->getClaimantContact()  << '\n';
            cout << "  Proof     : " << claim->getProofDescription() << '\n';
            cout << "  Item ID   : " << claim->getItemId()           << '\n';

            const Item* item = sys.findById(claim->getItemId());
            if (item) item->display();

            cout << "\n  Decision:\n";
            cout << "  1. VERIFY (approve claim)\n";
            cout << "  2. REJECT (deny claim)\n";
            cout << "  0. Skip (decide later)\n";
            Utils::printLine();
            int decision = Utils::readInt("  Your decision: ", 0, 2);

            if (decision == 1) {
                claim->verify();
                sys.updateItemStatus(claim->getItemId(), ItemStatus::CLAIMED);
                Utils::printSuccess("Claim " + claimId + " VERIFIED. Item marked as Claimed.");
                cout << "  Claimant can now collect the item.\n";
            } else if (decision == 2) {
                claim->reject();
                Utils::printSuccess("Claim " + claimId + " REJECTED.");
            }
            break;
        }

        case 3: {
            claimService.displayVerified();

            string claimId = Utils::readNonEmpty("  Enter Claim ID to complete (e.g., C001): ");
            Claim* claim = claimService.findById(claimId);
            if (!claim) {
                Utils::printError("Claim \"" + claimId + "\" not found.");
                return;
            }
            if (claim->getStatus() != ClaimStatus::VERIFIED) {
                Utils::printError("Claim " + claimId + " is not verified (status: "
                                  + claim->getStatus() + ").");
                return;
            }

            claim->complete();
            sys.updateItemStatus(claim->getItemId(), ItemStatus::RECOVERED);
            Utils::printSuccess("Claim " + claimId + " COMPLETED! Item "
                                + claim->getItemId() + " marked as Recovered.");
            cout << "  The item has been returned to its owner.\n";
            break;
        }
    }
}

// ---- NEW: DELETE ITEM HANDLER ----
void handleDeleteItem(TraceBackSystem& sys,
                      const NotificationService& notifService,
                      const ClaimService& claimService) {
    Utils::printHeader("DELETE / REMOVE AN ITEM");
    string id = Utils::readNonEmpty("  Enter Item ID to delete (e.g., L001 or F001): ");

    const Item* item = sys.findById(id);
    if (!item) {
        Utils::printError("No item found with ID \"" + id + "\".");
        return;
    }

    cout << "\n  Item to be deleted:\n";
    item->display();

    // Warn if active claim exists on this item
    if (claimService.hasActiveClaim(id)) {
        cout << "\n  [!] Warning: This item currently has an active claim pending/verified!\n";
    }

    cout << "\n  Are you sure you want to permanently delete this item?\n";
    cout << "  1. Yes, delete permanently\n";
    cout << "  0. Cancel (keep item)\n";
    Utils::printLine();
    int confirm = Utils::readInt("  Your choice: ", 0, 1);

    if (confirm == 1) {
        if (sys.deleteItem(id)) {
            // Save immediately to CSV
            FileManager::saveAll(sys, notifService, claimService);
            Utils::printSuccess("Item " + id + " has been permanently deleted and saved.");
        } else {
            Utils::printError("Failed to delete item " + id + ".");
        }
    } else {
        cout << "  [INFO] Deletion cancelled. Item retained.\n";
    }
}


// ============================================================
//  SECTION 10 — MAIN MENU AND ENTRY POINT
// ============================================================
void printMainMenu(const NotificationService& notifService,
                   const ClaimService& claimService) {
    Utils::printLine('=');
    cout << "  TRACEBACK  —  Smart Campus Lost & Found System\n";
    cout << "  Milestone 6 | C++17 | OOP Lab\n";
    Utils::printLine('=');
    cout << "  1.  Report a Lost Item\n";
    cout << "  2.  Report a Found Item\n";
    cout << "  3.  View All Items\n";
    cout << "  4.  View Lost Items Only\n";
    cout << "  5.  View Found Items Only\n";
    cout << "  6.  Search Item by ID\n";
    cout << "  7.  Find Matches for an Item\n";

    int unread = notifService.unreadCount();
    if (unread > 0)
        cout << "  8.  View Notifications  *** " << unread << " NEW ***\n";
    else
        cout << "  8.  View Notifications\n";

    cout << "  9.  Submit Ownership Claim\n";

    int pending = claimService.pendingCount();
    if (pending > 0)
        cout << "  10. Admin: Review Claims  *** " << pending << " PENDING ***\n";
    else
        cout << "  10. Admin: Review Claims\n";

    cout << "  11. Delete / Remove an Item\n";
    cout << "  0.  Exit (saves all data)\n";
    Utils::printLine();
}

int main() {
    cout << "\n  Welcome to TraceBack — Smart Campus Lost & Found System\n";
    cout << "  Milestone 6: File Persistence + Delete Feature\n\n";

    TraceBackSystem          system;
    WeightedMatchingStrategy strategy;
    MatchingEngine           engine(&strategy);
    NotificationService      notifService;
    ClaimService             claimService;

    // ---- LOAD saved data from CSV files on startup ----
    FileManager::loadAll(system, notifService, claimService);

    cout << "\n  Items: "         << system.totalItems()
         << "  |  Notifications: " << notifService.getAll().size()
         << "  |  Claims: "       << claimService.totalClaims() << "\n";

    while (true) {
        cout << '\n';
        printMainMenu(notifService, claimService);
        int choice = Utils::readInt("  Your choice: ", 0, 11);

        switch (choice) {
            case 1:  handleReportLost(system, engine, notifService);               break;
            case 2:  handleReportFound(system, engine, notifService);              break;
            case 3:  system.displayAllItems();                                     break;
            case 4:  system.displayLostItems();                                    break;
            case 5:  system.displayFoundItems();                                   break;
            case 6:  handleSearchById(system);                                     break;
            case 7:  handleFindMatches(system, engine);                            break;
            case 8:  notifService.viewAndMarkRead();                               break;
            case 9:  handleSubmitClaim(system, claimService);                      break;
            case 10: handleReviewClaims(system, claimService);                     break;
            case 11: handleDeleteItem(system, notifService, claimService);         break;
            case 0:
                FileManager::saveAll(system, notifService, claimService);
                cout << "\n  Goodbye! Thank you for using TraceBack.\n\n";
                return 0;
        }
    }
}
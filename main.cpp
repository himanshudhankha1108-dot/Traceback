// ============================================================
//  TraceBack — Smart Campus Lost & Found Recovery System
//  Milestone 3 (Modular Step 1): Modular Item.h Extraction
//  Standard : C++17
//  Compiler : clang++ -std=c++17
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

// Included from modular model folder
#include "include/models/Item.h"

using namespace std;

// ============================================================
//  SECTION 1 — UTILITY HELPERS  (namespace Utils)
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
//  SECTION 2 — DERIVED CLASS: LostItem
// ============================================================
class LostItem : public Item {
    string lastSeenDate_;
public:
    LostItem(string id, string name, string category, string color,
             string description, string location,
             string reportDate, string lastSeenDate)
        : Item(id, name, category, color, description, location, reportDate),
          lastSeenDate_(lastSeenDate)
    {}

    string getType() const override { return "LOST"; }

    void displayTypeSpecificInfo() const override {
        cout << "  Last Seen   : " << lastSeenDate_ << '\n';
    }

    const string& getLastSeenDate() const { return lastSeenDate_; }
};


// ============================================================
//  SECTION 3 — DERIVED CLASS: FoundItem
// ============================================================
class FoundItem : public Item {
    string storageLocation_;
public:
    FoundItem(string id, string name, string category, string color,
              string description, string foundLocation,
              string reportDate, string storageLocation)
        : Item(id, name, category, color, description, foundLocation, reportDate),
          storageLocation_(storageLocation)
    {}

    string getType() const override { return "FOUND"; }

    void displayTypeSpecificInfo() const override {
        cout << "  Storage     : " << storageLocation_ << '\n';
    }

    const string& getStorageLocation() const { return storageLocation_; }
};


// ============================================================
//  SECTION 4 — CORE SYSTEM: TraceBackSystem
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

    size_t totalItems()  const { return items_.size(); }
    int    lostCount()   const { return lostCounter_; }
    int    foundCount()  const { return foundCounter_; }
};


// ============================================================
//  SECTION 5 — MATCH RESULT (struct)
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
//  SECTION 6 — MATCHING STRATEGY (abstract interface)
// ============================================================
class MatchingStrategy {
public:
    virtual ~MatchingStrategy() = default;
    virtual MatchResult score(const Item& query,
                              const Item& candidate) const = 0;
};


// ============================================================
//  SECTION 7 — WEIGHTED MATCHING STRATEGY (concrete)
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

        // Signal 1: Category match (weight 30)
        if (toLower(query.getCategory()) == toLower(candidate.getCategory())) {
            result.score += 30;
            result.reasons.push_back(
                "Category match: " + candidate.getCategory() + " (+30)");
        }

        // Signal 2: Name word-overlap (weight 25)
        {
            double sim = wordOverlap(query.getName(), candidate.getName());
            int pts = (int)(sim * 25);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back(
                    "Name similarity: " + to_string((int)(sim*100)) +
                    "% overlap (+" + to_string(pts) + ")");
            }
        }

        // Signal 3: Color match (weight 20)
        if (toLower(query.getColor()) == toLower(candidate.getColor())) {
            result.score += 20;
            result.reasons.push_back(
                "Color match: " + candidate.getColor() + " (+20)");
        }

        // Signal 4: Description word-overlap (weight 15)
        {
            double sim = wordOverlap(query.getDescription(),
                                     candidate.getDescription());
            int pts = (int)(sim * 15);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back(
                    "Description overlap: " + to_string((int)(sim*100)) +
                    "% (+" + to_string(pts) + ")");
            }
        }

        // Signal 5: Location word-overlap (weight 10)
        {
            double sim = wordOverlap(query.getLocation(),
                                     candidate.getLocation());
            int pts = (int)(sim * 10);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back(
                    "Location overlap: " + to_string((int)(sim*100)) +
                    "% (+" + to_string(pts) + ")");
            }
        }

        // Signal 6: Date proximity bonus (up to +5)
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
                    result.reasons.push_back(
                        "Date proximity: " + to_string(diff) +
                        " day(s) apart (+" + to_string(bonus) + " bonus)");
                }
            }
        }

        result.score = min(100, max(0, result.score));
        return result;
    }
};


// ============================================================
//  SECTION 8 — MATCHING ENGINE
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
//  SECTION 9 — MENU HANDLER FUNCTIONS
// ============================================================
void printCategories() {
    cout << "  Suggested categories:\n"
         << "    Electronics  |  Books      |  Clothing   |  Stationery\n"
         << "    ID/Cards     |  Accessories|  Bags       |  Other\n\n";
}

void handleReportLost(TraceBackSystem& sys) {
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
}

void handleReportFound(TraceBackSystem& sys) {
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
                        ? "STRONG MATCH"
                        : "POSSIBLE MATCH — review needed";

    Utils::printLine();
    cout << "  Rank #" << rank << "  [" << confidence
         << "]  Score: " << r.score << "/100\n";
    Utils::printLine('-', 62);
    cout << "  Candidate ID   : " << candidate->getId()         << '\n';
    cout << "  Type           : " << candidate->getType()       << '\n';
    cout << "  Name           : " << candidate->getName()       << '\n';
    cout << "  Category       : " << candidate->getCategory()   << '\n';
    cout << "  Color          : " << candidate->getColor()      << '\n';
    cout << "  Location       : " << candidate->getLocation()   << '\n';
    cout << "  Report Date    : " << candidate->getReportDate() << '\n';
    cout << "  Description    : " << candidate->getDescription()<< '\n';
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


// ============================================================
//  SECTION 10 — MAIN MENU AND ENTRY POINT
// ============================================================
void printMainMenu() {
    Utils::printLine('=');
    cout << "  TRACEBACK  —  Smart Campus Lost & Found System\n";
    cout << "  Milestone 3 (Modular Step 1) | C++17 | OOP Lab\n";
    Utils::printLine('=');
    cout << "  1. Report a Lost Item\n";
    cout << "  2. Report a Found Item\n";
    cout << "  3. View All Items\n";
    cout << "  4. View Lost Items Only\n";
    cout << "  5. View Found Items Only\n";
    cout << "  6. Search Item by ID\n";
    cout << "  7. Find Matches for an Item\n";
    cout << "  0. Exit\n";
    Utils::printLine();
}

int main() {
    cout << "\n  Welcome to TraceBack — Smart Campus Lost & Found System\n";
    cout << "  Milestone 3: Safe Modularization (Step 1)\n";

    TraceBackSystem system;
    WeightedMatchingStrategy strategy;
    MatchingEngine           engine(&strategy);

    while (true) {
        cout << '\n';
        printMainMenu();
        int choice = Utils::readInt("  Your choice: ", 0, 7);

        switch (choice) {
            case 1: handleReportLost(system);               break;
            case 2: handleReportFound(system);              break;
            case 3: system.displayAllItems();               break;
            case 4: system.displayLostItems();              break;
            case 5: system.displayFoundItems();             break;
            case 6: handleSearchById(system);               break;
            case 7: handleFindMatches(system, engine);      break;
            case 0:
                cout << "\n  Goodbye! Thank you for using TraceBack.\n\n";
                return 0;
        }
    }
}
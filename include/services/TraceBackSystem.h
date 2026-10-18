#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <sstream>
#include <iomanip>
#include <algorithm>

#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/utils/Utils.h"
using namespace std;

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
    public:
    string reportLostItem(const string& name, const string& category,
                          const string& color, const string& description,
                          const string& location, const string& reportDate,
                          const string& lastSeenDate,
                          const string& reporterId = "anonymous",
                          const string& imagePath  = "") {
        string id = nextLostId();
        items_.push_back(make_unique<LostItem>(
            id, name, category, color, description,
            location, reportDate, lastSeenDate, reporterId, imagePath));
        return id;
    }

    string reportFoundItem(const string& name, const string& category,
                           const string& color, const string& description,
                           const string& location, const string& reportDate,
                           const string& storageLocation,
                           const string& reporterId = "anonymous",
                           const string& imagePath  = "") {
        string id = nextFoundId();
        items_.push_back(make_unique<FoundItem>(
            id, name, category, color, description,
            location, reportDate, storageLocation, reporterId, imagePath));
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
        // ---- 6-MONTH TTL AUTO-EXPIRY ENGINE ----
    // Automatically archives active items older than ttlDays (default 180 days = 6 months)
    int autoArchiveExpired(const string& currentDate, int ttlDays = 180) {
        if (!Utils::isValidDate(currentDate)) return 0;
        int curDays = stoi(currentDate.substr(0,4))*365 + stoi(currentDate.substr(5,2))*30 + stoi(currentDate.substr(8,2));
        int count = 0;

        for (auto& item : items_) {
            if (item->getStatus() == ItemStatus::ACTIVE) {
                string rDate = item->getReportDate();
                if (Utils::isValidDate(rDate)) {
                    int repDays = stoi(rDate.substr(0,4))*365 + stoi(rDate.substr(5,2))*30 + stoi(rDate.substr(8,2));
                    if ((curDays - repDays) >= ttlDays) {
                        item->setStatus(ItemStatus::ARCHIVED);
                        count++;
                    }
                }
            }
        }
        return count;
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
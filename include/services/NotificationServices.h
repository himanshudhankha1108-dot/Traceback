#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <set>

#include "include/models/Notification.h"
#include "include/services/MatchingEngine.h"
#include "include/utils/Utils.h"

using namespace std;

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
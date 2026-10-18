#pragma once

// ============================================================
//  Notification — Stores one match alert for the user
//
//  OOP CONCEPTS:
//  1. ENCAPSULATION  — all fields private, read via const getters
//  2. CONTROLLED MUTATION — only markAsRead() can change isRead_
//
//  Created automatically when a new item matches an existing one.
//  Stored inside NotificationService (Composition).
// ============================================================

#include <string>

class Notification {
    std::string id_;              // N001, N002, ...
    std::string message_;         // Human-readable alert text
    std::string queryItemId_;     // The newly reported item (e.g., L001)
    std::string matchedItemId_;   // The matched item (e.g., F003)
    int         score_;           // Match score (0–100)
    bool        isRead_;          // false = unread, true = read

public:
    Notification(std::string id,
                 std::string message,
                 std::string queryItemId,
                 std::string matchedItemId,
                 int score)
        : id_           (std::move(id)),
          message_      (std::move(message)),
          queryItemId_  (std::move(queryItemId)),
          matchedItemId_(std::move(matchedItemId)),
          score_        (score),
          isRead_       (false)
    {}

    // ---- Const getters ----
    const std::string& getId()            const { return id_; }
    const std::string& getMessage()       const { return message_; }
    const std::string& getQueryItemId()   const { return queryItemId_; }
    const std::string& getMatchedItemId() const { return matchedItemId_; }
    int                getScore()         const { return score_; }
    bool               isRead()           const { return isRead_; }

    // ---- Only way to mark as read ----
    void markAsRead() { isRead_ = true; }
};
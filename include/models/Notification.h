#pragma once
#include <string>

class Notification {
    std::string id_;              
    std::string message_;         
    std::string queryItemId_;     
    std::string matchedItemId_;   
    int         score_;           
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

    
    const std::string& getId()            const { return id_; }
    const std::string& getMessage()       const { return message_; }
    const std::string& getQueryItemId()   const { return queryItemId_; }
    const std::string& getMatchedItemId() const { return matchedItemId_; }
    int                getScore()         const { return score_; }
    bool               isRead()           const { return isRead_; }

    
    void markAsRead() { isRead_ = true; }
};
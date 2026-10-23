#pragma once
#include <string>
#include <utility>
#include <random>


namespace ClaimStatus {
    constexpr const char* PENDING   = "Pending";
    constexpr const char* VERIFIED  = "Verified";
    constexpr const char* REJECTED  = "Rejected";
    constexpr const char* COMPLETED = "Completed";
}

class Claim {
    std::string id_;                
    std::string itemId_;            
    std::string claimantName_;      
    std::string claimantContact_;   
    std::string proofDescription_;  
    std::string claimDate_;         
    std::string status_;            
    std::string claimantId_;        /
    std::string proofImagePath_;    
    std::string handoverToken_;     

    // Generates a 6-digit secure handover token
        static std::string generateToken() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_int_distribution<int> dis(100000, 999999);
        return "TB-" + std::to_string(dis(gen));
    }

public:
    Claim(std::string id,
          std::string itemId,
          std::string claimantName,
          std::string claimantContact,
          std::string proofDescription,
          std::string claimDate,
          std::string claimantId     = "anonymous",
          std::string proofImagePath = "",
          std::string handoverToken  = "")
        : id_               (std::move(id)),
          itemId_           (std::move(itemId)),
          claimantName_     (std::move(claimantName)),
          claimantContact_  (std::move(claimantContact)),
          proofDescription_ (std::move(proofDescription)),
          claimDate_        (std::move(claimDate)),
          status_           (ClaimStatus::PENDING),
          claimantId_       (std::move(claimantId)),
          proofImagePath_   (std::move(proofImagePath)),
          handoverToken_    (std::move(handoverToken))
    {}

    
    const std::string& getId()               const { return id_; }
    const std::string& getItemId()           const { return itemId_; }
    const std::string& getClaimantName()     const { return claimantName_; }
    const std::string& getClaimantContact()  const { return claimantContact_; }
    const std::string& getProofDescription() const { return proofDescription_; }
    const std::string& getClaimDate()        const { return claimDate_; }
    const std::string& getStatus()           const { return status_; }
    const std::string& getClaimantId()       const { return claimantId_; }
    const std::string& getProofImagePath()   const { return proofImagePath_; }
    const std::string& getHandoverToken()    const { return handoverToken_; }

    
    std::string verify() {
        if (status_ == ClaimStatus::PENDING) {
            status_ = ClaimStatus::VERIFIED;
            if (handoverToken_.empty()) {
                handoverToken_ = generateToken();
            }
            return handoverToken_;
        }
        return "";
    }

    bool reject() {
        if (status_ == ClaimStatus::PENDING) {
            status_ = ClaimStatus::REJECTED;
            return true;
        }
        return false;
    }

    bool completeWithToken(const std::string& enteredToken) {
        if (status_ == ClaimStatus::VERIFIED) {
            if (enteredToken == handoverToken_) {
                status_ = ClaimStatus::COMPLETED;
                return true;
            }
        }
        return false;
    }

    void setHandoverToken(const std::string& token) {
        handoverToken_ = token;
    }


    void forceStatus(const std::string& s) {
        if (s == ClaimStatus::PENDING  || s == ClaimStatus::VERIFIED ||
            s == ClaimStatus::REJECTED || s == ClaimStatus::COMPLETED) {
            status_ = s;
        }
    }
};
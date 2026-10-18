#pragma once

#include <iostream>
#include <string>
#include <stdexcept>
#include <utility>

namespace ItemStatus {
    constexpr const char* ACTIVE    = "Active";
    constexpr const char* CLAIMED   = "Claimed";
    constexpr const char* RECOVERED = "Recovered";
    constexpr const char* ARCHIVED  = "Archived"; // 6-month TTL Expiry
}
class Item {
private:
    std::string id_;
    std::string name_;
    std::string category_;
    std::string color_;
    std::string description_;
    std::string location_;
    std::string reportDate_;
    std::string status_;
    std::string reporterId_;  // User ID / Roll Number (for Web/Auth)
    std::string imagePath_;   // Path to uploaded photo (Optional)

protected:
    Item(std::string id,
         std::string name,
         std::string category,
         std::string color,
         std::string description,
         std::string location,
         std::string reportDate,
         std::string reporterId = "anonymous",
         std::string imagePath  = "")
        : id_         (std::move(id)),
          name_       (std::move(name)),
          category_   (std::move(category)),
          color_      (std::move(color)),
          description_(std::move(description)),
          location_   (std::move(location)),
          reportDate_ (std::move(reportDate)),
          status_     (ItemStatus::ACTIVE),
          reporterId_ (std::move(reporterId)),
          imagePath_  (std::move(imagePath))
    {
        if (id_.empty())   throw std::invalid_argument("Item ID cannot be empty.");
        if (name_.empty()) throw std::invalid_argument("Item name cannot be empty.");
    }

public:
    virtual ~Item() = default;
    Item(const Item&)            = delete;
    Item& operator=(const Item&) = delete;

    const std::string& getId()          const { return id_; }
    const std::string& getName()        const { return name_; }
    const std::string& getCategory()    const { return category_; }
    const std::string& getColor()       const { return color_; }
    const std::string& getDescription() const { return description_; }
    const std::string& getLocation()    const { return location_; }
    const std::string& getReportDate()  const { return reportDate_; }
    const std::string& getStatus()      const { return status_; }
    const std::string& getReporterId()  const { return reporterId_; }
    const std::string& getImagePath()   const { return imagePath_; }

       void setStatus(const std::string& newStatus) {
        if (newStatus == ItemStatus::ACTIVE    ||
            newStatus == ItemStatus::CLAIMED   ||
            newStatus == ItemStatus::RECOVERED ||
            newStatus == ItemStatus::ARCHIVED) {
            status_ = newStatus;
        } else {
            throw std::invalid_argument("Unknown status value: " + newStatus);
        }
    }

    virtual std::string getType() const = 0;
    virtual void displayTypeSpecificInfo() const = 0;

    virtual void display() const {
        std::cout << "--------------------------------------------------------------\n";
        std::cout << "  ID          : " << id_          << '\n';
        std::cout << "  Type        : " << getType()    << '\n';
        std::cout << "  Status      : " << status_      << '\n';
        std::cout << "  Reporter ID : " << reporterId_  << '\n';
        std::cout << "  Name        : " << name_        << '\n';
        std::cout << "  Category    : " << category_    << '\n';
        std::cout << "  Color       : " << color_       << '\n';
        std::cout << "  Location    : " << location_    << '\n';
        std::cout << "  Report Date : " << reportDate_  << '\n';
        std::cout << "  Image       : " << (imagePath_.empty() ? "None (No photo)" : imagePath_) << '\n';
        std::cout << "  Description : " << description_ << '\n';
        displayTypeSpecificInfo();
    }
};
#pragma once
#include "Item.h"
#include <string>
#include <iostream>


class FoundItem : public Item {
    std::string storageLocation_;

public:
        FoundItem(std::string id,
              std::string name,
              std::string category,
              std::string color,
              std::string description,
              std::string foundLocation,
              std::string reportDate,
              std::string storageLocation,
              std::string reporterId = "anonymous",
              std::string imagePath  = "")
        : Item(id, name, category, color, description, foundLocation, reportDate, reporterId, imagePath),
          storageLocation_(storageLocation)
    {}

    std::string getType() const override { return "FOUND"; }

    void displayTypeSpecificInfo() const override {
        std::cout << "  Storage     : " << storageLocation_ << '\n';
    }

    const std::string& getStorageLocation() const { return storageLocation_; }
};
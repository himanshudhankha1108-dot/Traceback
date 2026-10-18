#pragma once

// LostItem.h depends on Item.h — include karna zaroori hai
#include "Item.h"

#include <string>
#include <iostream>

// ============================================================
//  DERIVED CLASS: LostItem
//
//  OOP CONCEPTS:
//  1. INHERITANCE         — Item ke saare fields free mein milte hain
//  2. FUNCTION OVERRIDING — getType() aur displayTypeSpecificInfo()
//  3. CONSTRUCTOR CHAINING— Item() ko apni initialiser list mein call karta hai
//
//  Extra field: lastSeenDate_
//  (MatchingEngine is use date scoring ke liye karta hai)
// ============================================================
class LostItem : public Item {
    std::string lastSeenDate_;

public:
        LostItem(std::string id,
             std::string name,
             std::string category,
             std::string color,
             std::string description,
             std::string location,
             std::string reportDate,
             std::string lastSeenDate,
             std::string reporterId = "anonymous",
             std::string imagePath  = "")
        : Item(id, name, category, color, description, location, reportDate, reporterId, imagePath),
          lastSeenDate_(lastSeenDate)
    {}

    std::string getType() const override { return "LOST"; }

    void displayTypeSpecificInfo() const override {
        std::cout << "  Last Seen   : " << lastSeenDate_ << '\n';
    }

    const std::string& getLastSeenDate() const { return lastSeenDate_; }
};
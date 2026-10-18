#pragma once

// ============================================================
//  FileManager — CSV Persistence for TraceBack (Milestone 6)
//
//  OOP CONCEPTS:
//  1. SEPARATION OF CONCERNS — Persistence logic is separate
//     from business logic. The system classes don't know about files.
//  2. STATIC METHODS — FileManager has no state of its own.
//     It just provides file read/write operations.
//  3. ENCAPSULATION — CSV parsing details are hidden inside
//     private helper methods.
//
//  FILES MANAGED:
//    data/items.csv         — All lost and found items
//    data/claims.csv        — All ownership claims
//    data/notifications.csv — All match notifications
//    data/counters.csv      — ID counters (so IDs don't repeat)
//
//  Each save writes a complete fresh file (overwrite strategy).
//  Each load reads the file and pushes data into the system.
// ============================================================

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <set>
#include <memory>
#include <sys/stat.h>   // for mkdir on macOS

// We need the model headers to create objects
#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/models/Notification.h"
#include "include/models/Claim.h"
#include "include/services/TraceBackSystem.h"
#include "include/services/NotificationServices.h"
#include "include/services/ClaimService.h"

// ============================================================
//  FORWARD DECLARATIONS
//  These classes are defined in main2.cpp. FileManager needs
//  to call their persistence methods. We declare them here
//  so the compiler knows they exist.
// ============================================================
class TraceBackSystem;
class NotificationService;
class ClaimService;

class FileManager {
    // ---- DATA DIRECTORY PATH ----
    static const std::string DATA_DIR;

    // ========================================================
    //  CSV HELPER: Escape a field for safe CSV storage
    // ========================================================
    static std::string escapeCSV(const std::string& field) {
        bool needsQuoting = false;
        for (char c : field) {
            if (c == ',' || c == '"' || c == '\n' || c == '\r') {
                needsQuoting = true;
                break;
            }
        }
        if (!needsQuoting) return field;

        std::string result = "\"";
        for (char c : field) {
            if (c == '"') result += "\"\"";
            else          result += c;
        }
        result += "\"";
        return result;
    }

    // ========================================================
    //  CSV HELPER: Parse one CSV line into fields
    // ========================================================
    static std::vector<std::string> parseCSVLine(const std::string& line) {
        std::vector<std::string> fields;
        std::string current;
        bool inQuotes = false;

        for (size_t i = 0; i < line.size(); i++) {
            char c = line[i];

            if (inQuotes) {
                if (c == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') {
                        current += '"';
                        i++;
                    } else {
                        inQuotes = false;
                    }
                } else {
                    current += c;
                }
            } else {
                if (c == '"') {
                    inQuotes = true;
                } else if (c == ',') {
                    fields.push_back(current);
                    current.clear();
                } else {
                    current += c;
                }
            }
        }
        fields.push_back(current);
        return fields;
    }

    // ========================================================
    //  HELPER: Make sure the data/ directory exists
    // ========================================================
    static void ensureDataDir() {
        struct stat st;
        if (stat(DATA_DIR.c_str(), &st) != 0) {
            mkdir(DATA_DIR.c_str(), 0755);
        }
    }

    // ========================================================
    //  HELPER: Safe string to int conversion
    // ========================================================
    static int safeStoi(const std::string& s, int defaultVal = 0) {
        try { return std::stoi(s); }
        catch (...) { return defaultVal; }
    }

public:
    static void saveItems(const TraceBackSystem& system);
    static void loadItems(TraceBackSystem& system);

    static void saveClaims(const ClaimService& claimService);
    static void loadClaims(ClaimService& claimService);

    static void saveNotifications(const NotificationService& notifService);
    static void loadNotifications(NotificationService& notifService);

    static void saveCounters(const TraceBackSystem& system,
                             const NotificationService& notifService,
                             const ClaimService& claimService);
    static void loadCounters(TraceBackSystem& system,
                             NotificationService& notifService,
                             ClaimService& claimService);

    static void saveAll(const TraceBackSystem& system,
                        const NotificationService& notifService,
                        const ClaimService& claimService) {
        ensureDataDir();
        saveItems(system);
        saveClaims(claimService);
        saveNotifications(notifService);
        saveCounters(system, notifService, claimService);
        std::cout << "\n  [SAVE] All data saved to data/ folder.\n";
    }

    static void loadAll(TraceBackSystem& system,
                        NotificationService& notifService,
                        ClaimService& claimService) {
        ensureDataDir();
        loadCounters(system, notifService, claimService);
        loadItems(system);
        loadClaims(claimService);
        loadNotifications(notifService);
    }
};

// Static member initialization
const std::string FileManager::DATA_DIR = "data";

void FileManager::saveItems(const TraceBackSystem& system) {
    ofstream file(DATA_DIR + "/items.csv");
    if (!file.is_open()) {
        cerr << "  [ERR] Could not open data/items.csv for writing.\n";
        return;
    }

    file << "type,id,name,category,color,description,location,reportDate,status,extraField,reporterId,imagePath\n";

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
             << escapeCSV(extra)                  << ","
             << escapeCSV(item->getReporterId())  << ","
             << escapeCSV(item->getImagePath())   << "\n";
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
        string reporterId = (fields.size() >= 11) ? fields[10] : "anonymous";
        string imagePath  = (fields.size() >= 12) ? fields[11] : "";

        try {
            if (type == "LOST") {
                auto item = make_unique<LostItem>(
                    id, name, category, color, desc,
                    location, reportDate, extra, reporterId, imagePath);
                if (status != ItemStatus::ACTIVE) {
                    item->setStatus(status);
                }
                system.loadItem(std::move(item));
            } else if (type == "FOUND") {
                auto item = make_unique<FoundItem>(
                    id, name, category, color, desc,
                    location, reportDate, extra, reporterId, imagePath);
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
// ---- SAVE CLAIMS ----
void FileManager::saveClaims(const ClaimService& claimService) {
    ofstream file(DATA_DIR + "/claims.csv");
    if (!file.is_open()) return;

    file << "id,itemId,claimantName,claimantContact,proofDescription,claimDate,status,claimantId,proofImagePath,handoverToken\n";

    for (const auto& c : claimService.getAll()) {
        file << escapeCSV(c.getId())               << ","
             << escapeCSV(c.getItemId())           << ","
             << escapeCSV(c.getClaimantName())     << ","
             << escapeCSV(c.getClaimantContact())  << ","
             << escapeCSV(c.getProofDescription()) << ","
             << escapeCSV(c.getClaimDate())        << ","
             << escapeCSV(c.getStatus())           << ","
             << escapeCSV(c.getClaimantId())       << ","
             << escapeCSV(c.getProofImagePath())   << ","
             << escapeCSV(c.getHandoverToken())    << "\n";
    }
}

// ---- LOAD CLAIMS ----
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

        string claimantId     = (fields.size() >= 8)  ? fields[7] : "anonymous";
        string proofImagePath = (fields.size() >= 9)  ? fields[8] : "";
        string handoverToken  = (fields.size() >= 10) ? fields[9] : "";

        try {
            Claim claim(fields[0], fields[1], fields[2],
                        fields[3], fields[4], fields[5],
                        claimantId, proofImagePath, handoverToken);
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
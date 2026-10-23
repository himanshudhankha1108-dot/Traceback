// ============================================================
//  TraceBack — Smart Campus Lost & Found Recovery System
//  Milestone 6: File Persistence + Secure OTP Handover + TTL
//  Standard : C++17
//  Compiler : clang++ -std=c++17 -Wall -Wextra -I. -o traceback main2.cpp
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
#include <set>
#include <fstream>

#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/models/Notification.h"
#include "include/models/Claim.h"
#include "include/utils/Utils.h"
#include "include/services/TraceBackSystem.h"
#include "include/services/MatchingEngine.h"
#include "include/services/NotificationServices.h"
#include "include/services/ClaimService.h"
#include "include/services/FileManager.h"

using namespace std;

// ============================================================
//  SECTION 9 — MENU HANDLERS
// ============================================================
void printCategories() {
    cout << "  Suggested categories:\n"
         << "    Electronics  |  Books      |  Clothing   |  Stationery\n"
         << "    ID/Cards     |  Accessories|  Bags       |  Other\n\n";
}

void handleReportLost(TraceBackSystem& sys,
                      const MatchingEngine& engine,
                      NotificationService& notifService) {
    Utils::printHeader("REPORT LOST ITEM");
    printCategories();
    string reporterId = Utils::readLine("  Reporter Student ID (e.g. 2K23/CO/001): ");
    if (reporterId.empty()) reporterId = "anonymous";
    string name     = Utils::readNonEmpty("  Item name       : ");
    string category = Utils::readNonEmpty("  Category        : ");
    string color    = Utils::readNonEmpty("  Color           : ");
    string desc     = Utils::readNonEmpty("  Description     : ");
    string location = Utils::readNonEmpty("  Last known loc  : ");
    string repDate  = Utils::readDate    ("  Report date     (YYYY-MM-DD): ");
    string seenDate = Utils::readDate    ("  Last seen date  (YYYY-MM-DD): ");
    string image    = Utils::readLine    ("  Photo path/URL (Optional, press Enter to skip): ");

    string id = sys.reportLostItem(name, category, color, desc,
                                   location, repDate, seenDate, reporterId, image);
    Utils::printSuccess("Lost item reported. Assigned ID: " + id);

    const Item* newItem = sys.findById(id);
    if (newItem) {
        vector<MatchResult> matches = engine.findMatches(*newItem, sys);
        int count = notifService.generateNotifications(id, matches);
        if (count > 0)
            cout << "\n  [!] " << count << " potential match(es) found!\n"
                 << "      Check Notifications (option 8) for details.\n";
    }
}

void handleReportFound(TraceBackSystem& sys,
                       const MatchingEngine& engine,
                       NotificationService& notifService) {
    Utils::printHeader("REPORT FOUND ITEM");
    printCategories();
    string reporterId = Utils::readLine("  Finder Student ID (e.g. 2K23/CO/002): ");
    if (reporterId.empty()) reporterId = "anonymous";
    string name     = Utils::readNonEmpty("  Item name           : ");
    string category = Utils::readNonEmpty("  Category            : ");
    string color    = Utils::readNonEmpty("  Color               : ");
    string desc     = Utils::readNonEmpty("  Description         : ");
    string location = Utils::readNonEmpty("  Where item was found: ");
    string repDate  = Utils::readDate    ("  Report date         (YYYY-MM-DD): ");
    string storage  = Utils::readNonEmpty("  Storage location    : ");
    string image    = Utils::readLine    ("  Photo path/URL (Optional, press Enter to skip): ");

    string id = sys.reportFoundItem(name, category, color, desc,
                                    location, repDate, storage, reporterId, image);
    Utils::printSuccess("Found item reported. Assigned ID: " + id);

    const Item* newItem = sys.findById(id);
    if (newItem) {
        vector<MatchResult> matches = engine.findMatches(*newItem, sys);
        int count = notifService.generateNotifications(id, matches);
        if (count > 0)
            cout << "\n  [!] " << count << " potential match(es) found!\n"
                 << "      Check Notifications (option 8) for details.\n";
    }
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
                        ? "STRONG MATCH" : "POSSIBLE MATCH — review needed";
    Utils::printLine();
    cout << "  Rank #" << rank << "  [" << confidence
         << "]  Score: " << r.score << "/100\n";
    Utils::printLine('-', 62);
    cout << "  Candidate ID   : " << candidate->getId()          << '\n';
    cout << "  Type           : " << candidate->getType()        << '\n';
    cout << "  Name           : " << candidate->getName()        << '\n';
    cout << "  Category       : " << candidate->getCategory()    << '\n';
    cout << "  Color          : " << candidate->getColor()       << '\n';
    cout << "  Location       : " << candidate->getLocation()    << '\n';
    cout << "  Report Date    : " << candidate->getReportDate()  << '\n';
    cout << "  Description    : " << candidate->getDescription() << '\n';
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

// ---- Submit a claim ----
void handleSubmitClaim(const TraceBackSystem& sys,
                       ClaimService& claimService) {
    Utils::printHeader("SUBMIT OWNERSHIP CLAIM");

    string itemId = Utils::readNonEmpty("  Item ID to claim (e.g., F001): ");

    const Item* item = sys.findById(itemId);
    if (!item) {
        Utils::printError("No item found with ID \"" + itemId + "\".");
        return;
    }

    cout << "\n  You are claiming this item:\n";
    item->display();

    if (item->getStatus() != ItemStatus::ACTIVE) {
        Utils::printError("This item is already " + item->getStatus() +
                          ". Cannot submit a new claim.");
        return;
    }

    if (claimService.hasActiveClaim(itemId)) {
        Utils::printError("This item already has an active claim. "
                          "Please wait for admin review.");
        return;
    }

    cout << "\n  Please provide your details:\n";
    string claimantId = Utils::readLine("  Your Student ID  : ");
    if (claimantId.empty()) claimantId = "anonymous";
    string name    = Utils::readNonEmpty("  Your name        : ");
    string contact = Utils::readNonEmpty("  Contact (email)  : ");
    string proof   = Utils::readNonEmpty("  Proof of ownership\n"
                                         "  (describe something only the owner would know):\n"
                                         "  > ");
    string date    = Utils::readDate    ("  Today's date     (YYYY-MM-DD): ");
    string proofImg= Utils::readLine    ("  Proof Photo path/receipt (Optional, press Enter to skip): ");

    string claimId = claimService.submitClaim(itemId, name, contact, proof, date, claimantId, proofImg);
    Utils::printSuccess("Claim submitted! Assigned Claim ID: " + claimId);
    cout << "  Status: PENDING — an admin will review your claim.\n";
    cout << "  Tip: You can check your claim status anytime using Option 10.\n";
}

// ---- Student Portal: Track Claim & View OTP ----
void handleTrackClaim(const ClaimService& claimService) {
    Utils::printHeader("TRACK MY CLAIM STATUS (Student Portal)");
    string claimId = Utils::readNonEmpty("  Enter your Claim ID (e.g., C001): ");

    const Claim* claim = nullptr;
    for (const auto& c : claimService.getAll()) {
        if (c.getId() == claimId) {
            claim = &c;
            break;
        }
    }

    if (!claim) {
        Utils::printError("No claim found with ID \"" + claimId + "\".");
        return;
    }

    Utils::printLine();
    cout << "  Claim ID     : " << claim->getId()           << '\n';
    cout << "  Item ID      : " << claim->getItemId()       << '\n';
    cout << "  Claimant     : " << claim->getClaimantName() << '\n';
    cout << "  Status       : " << claim->getStatus()       << '\n';

    if (claim->getStatus() == ClaimStatus::PENDING) {
        cout << "\n  [INFO] Your claim is currently under Admin Review. Please check back later.\n";
    } else if (claim->getStatus() == ClaimStatus::VERIFIED) {
        cout << "\n  ==============================================================\n";
        cout << "  CONGRATULATIONS! YOUR CLAIM HAS BEEN VERIFIED.\n";
        cout << "  >>> YOUR SECURE HANDOVER OTP : [ " << claim->getHandoverToken() << " ] <<<\n";
        cout << "  ==============================================================\n";
        cout << "  Instructions: Show this OTP or QR code to the Library/Desk guard to collect your item.\n";
    } else if (claim->getStatus() == ClaimStatus::COMPLETED) {
        cout << "\n  [SUCCESS] This item has already been collected and handed over.\n";
    } else if (claim->getStatus() == ClaimStatus::REJECTED) {
        cout << "\n  [NOTICE] Your claim was rejected by Admin due to insufficient proof.\n";
    }
    Utils::printLine();
}

// ---- Admin review claims ----
void handleReviewClaims(TraceBackSystem& sys,
                        ClaimService& claimService) {
    Utils::printHeader("ADMIN: REVIEW CLAIMS");
    cout << "  1. View all claims\n";
    cout << "  2. Review a pending claim (verify/reject)\n";
    cout << "  3. Complete physical handover (verify claimant OTP)\n";
    cout << "  0. Back to main menu\n";
    Utils::printLine();

    int sub = Utils::readInt("  Admin choice: ", 0, 3);

    switch (sub) {
        case 0: return;

        case 1:
            claimService.displayAll();
            break;

        case 2: {
            claimService.displayPending();
            if (claimService.pendingCount() == 0) return;

            string claimId = Utils::readNonEmpty("  Enter Claim ID to review (e.g., C001): ");
            Claim* claim = claimService.findById(claimId);
            if (!claim) {
                Utils::printError("Claim \"" + claimId + "\" not found.");
                return;
            }
            if (claim->getStatus() != ClaimStatus::PENDING) {
                Utils::printError("Claim " + claimId + " is not pending (status: "
                                  + claim->getStatus() + ").");
                return;
            }

            Utils::printHeader("REVIEWING CLAIM: " + claimId);
            cout << "  Claimant  : " << claim->getClaimantName()     << '\n';
            cout << "  Contact   : " << claim->getClaimantContact()  << '\n';
            cout << "  Proof     : " << claim->getProofDescription() << '\n';
            cout << "  Item ID   : " << claim->getItemId()           << '\n';

            const Item* item = sys.findById(claim->getItemId());
            if (item) item->display();

            cout << "\n  Decision:\n";
            cout << "  1. VERIFY (approve claim)\n";
            cout << "  2. REJECT (deny claim)\n";
            cout << "  0. Skip (decide later)\n";
            Utils::printLine();
            int decision = Utils::readInt("  Your decision: ", 0, 2);

            if (decision == 1) {
                string token = claim->verify();
                sys.updateItemStatus(claim->getItemId(), ItemStatus::CLAIMED);
                Utils::printSuccess("Claim " + claimId + " VERIFIED! Item marked as Claimed.");
                cout << "\n  ==============================================================\n";
                cout << "  >>> SECURE HANDOVER OTP GENERATED FOR USER : [ " << token << " ] <<<\n";
                cout << "  ==============================================================\n";
                cout << "  Note: The claimant can view this OTP in their portal (Option 10).\n";
            } else if (decision == 2) {
                claim->reject();
                Utils::printSuccess("Claim " + claimId + " REJECTED.");
            }
            break;
        }

                case 3: {
            claimService.displayVerified();
            if (claimService.getAll().empty()) return;

            cout << "\n  --- SECURE PHYSICAL HANDOVER VERIFICATION ---\n";
            string token = Utils::readNonEmpty("  Scan / Enter Claimant's Handover OTP (e.g. TB-116807): ");

            Claim* claim = claimService.findByToken(token);
            if (!claim) {
                Utils::printError("SECURITY ALERT: Invalid OTP! No verified claim matches this code.");
                return;
            }

            if (claim->getStatus() != ClaimStatus::VERIFIED) {
                Utils::printError("This claim is not in Verified state (Status: " + claim->getStatus() + ").");
                return;
            }

            // Find item to show Guard where it is stored!
            const Item* item = sys.findById(claim->getItemId());

            cout << "\n  ==============================================================\n";
            cout << "  >>> [VERIFICATION SUCCESS] CLAIMANT IDENTITY CONFIRMED! <<<\n";
            cout << "  ==============================================================\n";
            cout << "  Handover To   : " << claim->getClaimantName() << " (ID: " << claim->getClaimantId() << ")\n";
            cout << "  Contact       : " << claim->getClaimantContact() << "\n";
            cout << "  Item ID       : " << claim->getItemId() << "\n";
            if (item) {
                cout << "  Item Name     : " << item->getName() << " (" << item->getColor() << ")\n";
                // Show storage location to the guard!
                const FoundItem* found = dynamic_cast<const FoundItem*>(item);
                if (found) {
                    cout << "  >>> STORAGE LOCATION : [ " << found->getStorageLocation() << " ] <<<\n";
                    cout << "      (Guard: Pick item from this shelf/locker and hand over!)\n";
                }
            }
            cout << "  ==============================================================\n";

            claim->completeWithToken(token);
            sys.updateItemStatus(claim->getItemId(), ItemStatus::RECOVERED);
            FileManager::saveAll(sys, notifService, claimService);
            Utils::printSuccess("Item marked as RECOVERED and successfully handed over!");
            break;
        }
    }
}

// ---- DELETE ITEM HANDLER ----
void handleDeleteItem(TraceBackSystem& sys,
                      const NotificationService& notifService,
                      const ClaimService& claimService) {
    Utils::printHeader("DELETE / REMOVE AN ITEM");
    string id = Utils::readNonEmpty("  Enter Item ID to delete (e.g., L001 or F001): ");

    const Item* item = sys.findById(id);
    if (!item) {
        Utils::printError("No item found with ID \"" + id + "\".");
        return;
    }

    cout << "\n  Item to be deleted:\n";
    item->display();

    if (claimService.hasActiveClaim(id)) {
        cout << "\n  [!] Warning: This item currently has an active claim pending/verified!\n";
    }

    cout << "\n  Are you sure you want to permanently delete this item?\n";
    cout << "  1. Yes, delete permanently\n";
    cout << "  0. Cancel (keep item)\n";
    Utils::printLine();
    int confirm = Utils::readInt("  Your choice: ", 0, 1);

    if (confirm == 1) {
        if (sys.deleteItem(id)) {
            FileManager::saveAll(sys, notifService, claimService);
            Utils::printSuccess("Item " + id + " has been permanently deleted and saved.");
        } else {
            Utils::printError("Failed to delete item " + id + ".");
        }
    } else {
        cout << "  [INFO] Deletion cancelled. Item retained.\n";
    }
}

// ============================================================
//  SECTION 10 — MAIN MENU AND ENTRY POINT
// ============================================================
void printMainMenu(const NotificationService& notifService,
                   const ClaimService& claimService) {
    Utils::printLine('=');
    cout << "  TRACEBACK  —  Smart Campus Lost & Found System\n";
    cout << "  Milestone 6 | C++17 | OOP Lab\n";
    Utils::printLine('=');
    cout << "  1.  Report a Lost Item\n";
    cout << "  2.  Report a Found Item\n";
    cout << "  3.  View All Items\n";
    cout << "  4.  View Lost Items Only\n";
    cout << "  5.  View Found Items Only\n";
    cout << "  6.  Search Item by ID\n";
    cout << "  7.  Find Matches for an Item\n";

    int unread = notifService.unreadCount();
    if (unread > 0)
        cout << "  8.  View Notifications  *** " << unread << " NEW ***\n";
    else
        cout << "  8.  View Notifications\n";

    cout << "  9.  Submit Ownership Claim\n";
    cout << "  10. Track My Claim Status (View OTP)\n";

    int pending = claimService.pendingCount();
    if (pending > 0)
        cout << "  11. Admin: Review Claims  *** " << pending << " PENDING ***\n";
    else
        cout << "  11. Admin: Review Claims\n";

    cout << "  12. Delete / Remove an Item\n";
    cout << "  0.  Exit (saves all data)\n";
    Utils::printLine();
}

int main() {
    cout << "\n  Welcome to TraceBack — Smart Campus Lost & Found System\n";
    cout << "  Milestone 6: File Persistence + Secure Handover + TTL\n\n";

    TraceBackSystem          system;
    WeightedMatchingStrategy strategy;
    MatchingEngine           engine(&strategy);
    NotificationService      notifService;
    ClaimService             claimService;

    // ---- LOAD saved data from CSV files on startup ----
    FileManager::loadAll(system, notifService, claimService);

    // ---- AUTOMATIC 6-MONTH TTL EXPIRY CHECK ----
    int archivedCount = system.autoArchiveExpired("2026-10-17", 180);
    if (archivedCount > 0) {
        cout << "  [TTL CLEANUP] " << archivedCount << " item(s) older than 6 months auto-archived.\n";
    }

    cout << "\n  Items: "         << system.totalItems()
         << "  |  Notifications: " << notifService.getAll().size()
         << "  |  Claims: "       << claimService.totalClaims() << "\n";

    while (true) {
        cout << '\n';
        printMainMenu(notifService, claimService);
        int choice = Utils::readInt("  Your choice: ", 0, 12);

        switch (choice) {
            case 1:  handleReportLost(system, engine, notifService);               break;
            case 2:  handleReportFound(system, engine, notifService);              break;
            case 3:  system.displayAllItems();                                     break;
            case 4:  system.displayLostItems();                                    break;
            case 5:  system.displayFoundItems();                                   break;
            case 6:  handleSearchById(system);                                     break;
            case 7:  handleFindMatches(system, engine);                            break;
            case 8:  notifService.viewAndMarkRead();                               break;
            case 9:  handleSubmitClaim(system, claimService);                      break;
            case 10: handleTrackClaim(claimService);                               break;
            case 11: handleReviewClaims(system, claimService);                     break;
            case 12: handleDeleteItem(system, notifService, claimService);         break;
            case 0:
                FileManager::saveAll(system, notifService, claimService);
                cout << "\n  Goodbye! Thank you for using TraceBack.\n\n";
                return 0;
        }
    }
}
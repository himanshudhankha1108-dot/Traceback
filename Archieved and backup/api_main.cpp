// File: api_main.cpp
#include <iostream>
#include <string>
#include <vector>
#include <exception>

#include "include/json.hpp"
#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/models/Claim.h"
#include "include/services/TraceBackSystem.h"
#include "include/services/MatchingEngine.h"
#include "include/services/ClaimService.h"
#include "include/services/NotificationServices.h"
#include "include/services/FileManager.h"

using json = nlohmann::json;
using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << json{{"status", "error"}, {"message", "Missing CLI arguments"}}.dump() << endl;
        return 1;
    }

    string action = "", payload_str = "{}";
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--action" && i + 1 < argc) action = argv[++i];
        else if (arg == "--payload" && i + 1 < argc) payload_str = argv[++i];
    }

    json payload;
    try {
        payload = json::parse(payload_str);
    } catch (const exception&) {
        cout << json{{"status", "error"}, {"message", "Invalid JSON payload"}}.dump() << endl;
        return 1;
    }

    TraceBackSystem system;
    ClaimService claimService;
    NotificationService notifService;
    WeightedMatchingStrategy strategy;
    MatchingEngine matcher(&strategy);

    // 1. Load persisted CSV state (Exact signature: system, notifService, claimService)
    FileManager::loadAll(system, notifService, claimService);

    // 2. 6-Month TTL Archival Check on startup
    system.autoArchiveExpired("2026-10-17", 180);

    json response;

    try {
        if (action == "ping") {
            response["status"] = "success";
            response["message"] = "TraceBack C++17 Core Engine Online";
        }
        else if (action == "get_items") {
            json arr = json::array();
            for (const auto& item : system.getItems()) {
                string extra = "";
                if (item->getType() == "LOST") {
                    const LostItem* l = dynamic_cast<const LostItem*>(item.get());
                    if (l) extra = l->getLastSeenDate();
                } else {
                    const FoundItem* f = dynamic_cast<const FoundItem*>(item.get());
                    if (f) extra = f->getStorageLocation();
                }

                arr.push_back({
                    {"id", item->getId()},
                    {"type", item->getType()},
                    {"name", item->getName()},
                    {"category", item->getCategory()},
                    {"color", item->getColor()},
                    {"description", item->getDescription()},
                    {"location", item->getLocation()},
                    {"reportDate", item->getReportDate()},
                    {"status", item->getStatus()},
                    {"reporterId", item->getReporterId()},
                    {"imagePath", item->getImagePath()},
                    {"extraField", extra}
                });
            }
            response["status"] = "success";
            response["data"] = arr;
        }
        else if (action == "report_lost") {
            string id = system.reportLostItem(
                payload.value("name", "Unknown"),
                payload.value("category", "Other"),
                payload.value("color", "N/A"),
                payload.value("description", ""),
                payload.value("location", "Campus"),
                payload.value("reportDate", "2026-10-17"),
                payload.value("lastSeenDate", "2026-10-17"),
                payload.value("reporterId", "anonymous"),
                payload.value("imagePath", "")
            );

            // Generate match notifications
            const Item* newItem = system.findById(id);
            if (newItem) {
                auto matches = matcher.findMatches(*newItem, system);
                notifService.generateNotifications(id, matches);
            }

            FileManager::saveAll(system, notifService, claimService);
            response = {{"status", "success"}, {"id", id}};
        }
        else if (action == "report_found") {
            string id = system.reportFoundItem(
                payload.value("name", "Unknown"),
                payload.value("category", "Other"),
                payload.value("color", "N/A"),
                payload.value("description", ""),
                payload.value("location", "Campus"),
                payload.value("reportDate", "2026-10-17"),
                payload.value("storageLocation", payload.value("storageLocation", "Main Guard Desk")),
                payload.value("reporterId", "anonymous"),
                payload.value("imagePath", "")
            );

            const Item* newItem = system.findById(id);
            if (newItem) {
                auto matches = matcher.findMatches(*newItem, system);
                notifService.generateNotifications(id, matches);
            }

            FileManager::saveAll(system, notifService, claimService);
            response = {{"status", "success"}, {"id", id}};
        }
        else if (action == "get_matches") {
            string itemId = payload.value("itemId", "");
            const Item* queryItem = system.findById(itemId);
            json arr = json::array();
            if (queryItem) {
                auto matches = matcher.findMatches(*queryItem, system);
                for (const auto& m : matches) {
                    const Item* matched = system.findById(m.candidateId);
                    if (matched) {
                        arr.push_back({
                            {"id", matched->getId()},
                            {"name", matched->getName()},
                            {"category", matched->getCategory()},
                            {"color", matched->getColor()},
                            {"location", matched->getLocation()},
                            {"status", matched->getStatus()},
                            {"type", matched->getType()},
                            {"score", m.score},
                            {"reasons", m.reasons}
                        });
                    }
                }
            }
            response = {{"status", "success"}, {"data", arr}};
        }
                else if (action == "submit_claim") {
            string itemId = payload.value("itemId", "");
            string claimantId = payload.value("claimantId", "anonymous");

            const Item* itm = system.findById(itemId);
            if (!itm) {
                response = {{"status", "error"}, {"message", "Target item does not exist."}};
            } else if (itm->getStatus() == ItemStatus::RECOVERED) {
                response = {{"status", "error"}, {"message", "This item has already been recovered and handed over to its owner."}};
            } else if (claimService.hasClaimantActiveClaim(itemId, claimantId)) {
                response = {{"status", "error"}, {"message", "You already have an active pending claim for this item with Roll No '" + claimantId + "'."}};
            } else {
                string claimId = claimService.submitClaim(
                    itemId,
                    payload.value("name", ""),
                    payload.value("contact", ""),
                    payload.value("proof", ""),
                    payload.value("claimDate", "2026-10-17"),
                    claimantId,
                    payload.value("proofImagePath", "")
                );
                FileManager::saveClaims(claimService);
                FileManager::saveCounters(system, notifService, claimService);
                response = {{"status", "success"}, {"claimId", claimId}};
            }
        }
        else if (action == "reject_claim") {
            string claimId = payload.value("claimId", "");
            Claim* c = claimService.findById(claimId);
            if (c && c->getStatus() == ClaimStatus::PENDING) {
                c->reject();
                FileManager::saveClaims(claimService);
                response = {{"status", "success"}, {"claimId", claimId}};
            } else {
                response = {{"status", "error"}, {"message", "Invalid or non-pending claim"}};
            }
        }
        else if (action == "get_claims") {
            json arr = json::array();
            for (const auto& c : claimService.getAll()) {
                arr.push_back({
                    {"id", c.getId()},
                    {"itemId", c.getItemId()},
                    {"claimantName", c.getClaimantName()},
                    {"claimantId", c.getClaimantId()},
                    {"contact", c.getClaimantContact()},
                    {"proof", c.getProofDescription()},
                    {"status", c.getStatus()},
                    {"claimDate", c.getClaimDate()},
                    {"handoverToken", c.getHandoverToken()}
                });
            }
            response = {{"status", "success"}, {"data", arr}};
        }
        else if (action == "track_claim") {
            string claimId = payload.value("claimId", "");
            Claim* c = claimService.findById(claimId);
            if (c) {
                response = {
                    {"status", "success"},
                    {"claim", {
                        {"id", c->getId()},
                        {"itemId", c->getItemId()},
                        {"claimantName", c->getClaimantName()},
                        {"claimantId", c->getClaimantId()},
                        {"contact", c->getClaimantContact()},
                        {"proof", c->getProofDescription()},
                        {"status", c->getStatus()},
                        {"handoverToken", c->getHandoverToken()}
                    }}
                };
            } else {
                response = {{"status", "error"}, {"message", "Claim not found"}};
            }
        }
        else if (action == "verify_claim") {
            string claimId = payload.value("claimId", "");
            Claim* c = claimService.findById(claimId);
            if (c && c->getStatus() == ClaimStatus::PENDING) {
                string token = c->verify();
                system.updateItemStatus(c->getItemId(), ItemStatus::CLAIMED);
                FileManager::saveAll(system, notifService, claimService);
                response = {{"status", "success"}, {"claimId", claimId}, {"otp", token}};
            } else {
                response = {{"status", "error"}, {"message", "Invalid or non-pending claim"}};
            }
        }
        else if (action == "handover_otp") {
            string token = payload.value("otp", "");
            string cleanToken;
            for (char ch : token) if (isalnum((unsigned char)ch)) cleanToken += toupper((unsigned char)ch);

            Claim* matchedClaim = nullptr;
            for (const auto& c : claimService.getAll()) {
                string cToken;
                for (char ch : c.getHandoverToken()) if (isalnum((unsigned char)ch)) cToken += toupper((unsigned char)ch);
                if (c.getStatus() == ClaimStatus::VERIFIED && cToken == cleanToken) {
                    matchedClaim = claimService.findById(c.getId());
                    break;
                }
            }

            if (matchedClaim) {
                matchedClaim->completeWithToken(matchedClaim->getHandoverToken());
                system.updateItemStatus(matchedClaim->getItemId(), ItemStatus::RECOVERED);
                
                string storageLoc = "Main Reception Desk";
                string itemName = "Item";
                const Item* it = system.findById(matchedClaim->getItemId());
                if (it) {
                    itemName = it->getName();
                    const FoundItem* f = dynamic_cast<const FoundItem*>(it);
                    if (f) storageLoc = f->getStorageLocation();
                }

                FileManager::saveAll(system, notifService, claimService);
                response = {
                    {"status", "success"},
                    {"message", "Handover Verified"},
                    {"claimantName", matchedClaim->getClaimantName()},
                    {"claimantId", matchedClaim->getClaimantId()},
                    {"itemId", matchedClaim->getItemId()},
                    {"itemName", itemName},
                    {"storageLocation", storageLoc}
                };
            } else {
                response = {{"status", "error"}, {"message", "Invalid OTP or Claim not in verified state"}};
            }
        }
        else if (action == "resolve_item") {
            string itemId = payload.value("itemId", "");
            bool ok = system.updateItemStatus(itemId, ItemStatus::RECOVERED);
            if (ok) {
                FileManager::saveAll(system, notifService, claimService);
                response = {{"status", "success"}, {"message", "Item marked as Recovered"}, {"itemId", itemId}};
            } else {
                response = {{"status", "error"}, {"message", "Item not found or could not update status"}};
            }
        }
    } catch (const exception& e) {
        response = {{"status", "error"}, {"message", e.what()}};
    }

    cout << response.dump() << endl;
    return 0;
}
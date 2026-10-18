# 🔍 TraceBack — Smart Campus Lost & Found System
> **An Enterprise-Grade Campus Recovery Engine featuring C++17 Core Microservice, Levenshtein Fuzzy Matching, Anti-Fraud Two-Factor Handover, and a Modern Responsive Web UI.**

![C++17](https://img.shields.io/badge/Language-C%2B%2B17-blue.svg?style=flat-square&logo=cplusplus)
![Python](https://img.shields.io/badge/Backend-FastAPI-009688.svg?style=flat-square&logo=fastapi)
![Frontend](https://img.shields.io/badge/Frontend-TailwindCSS%20%2B%20Vanilla%20JS-38B2AC.svg?style=flat-square&logo=tailwind-css)
![Platform](https://img.shields.io/badge/Target-DTU%20Campus-red.svg?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-green.svg?style=flat-square)

---

## 📌 Executive Summary & Motivation
Traditional campus lost and found programs suffer from three critical bottlenecks:
1. **Inefficient Exact Keyword Lookups:** Inability to handle student spelling mistakes (e.g., `macbok` vs `macbook`) or semantic synonyms (`notebook` vs `laptop`).
2. **Fraudulent & Untracked Handovers:** Anyone can walk up to a reception desk and verbally claim a high-value item without unforgeable verification.
3. **Database Clutter:** Abandoned items remain active for years without automated lifecycle cleanup.

**TraceBack** eliminates these flaws by transitioning from standard console menus to a **Full-Stack Microservice Architecture**:
- A **C++17 Core Engine** running $\mathcal{O}(M \times N)$ Levenshtein distance calculations and domain synonym mapping.
- A **FastAPI REST Bridge** managing async concurrency, image uploads, and input validation.
- A **Glassmorphic Tailwind Web Portal** providing real-time item feeds, celebratory OTP badges, and guard custody tools.

---

## 🏛️ System Architecture

```text
 ┌────────────────────────────────────────────────────────────────────────┐
 │                      Modern Web Client (HTML5 / TailwindCSS)           │
 │   - Explore Items Feed     - Live Photo Preview     - Claim Modal      │
 │   - Student OTP Tracker    - Guard Handover Console - Search & Filters │
 └───────────────────────────────────┬────────────────────────────────────┘
                                     │ JSON / Multipart Form-Data (HTTP)
                                     ▼
 ┌────────────────────────────────────────────────────────────────────────┐
 │                        FastAPI Backend (app.py)                        │
 │   - Async Concurrency & Request Queueing                               │
 │   - Image File Handler (uploads/)                                      │
 │   - Subprocess JSON Bridge (Spawns ./traceback_api)                    │
 └───────────────────────────────────┬────────────────────────────────────┘
                                     │ CLI Arguments + Stdin/Stdout JSON
                                     ▼
 ┌────────────────────────────────────────────────────────────────────────┐
 │                   C++17 Core Engine (traceback_api)                    │
 │                                                                        │
 │   ├── Models: Item (Abstract), LostItem, FoundItem, Claim              │
 │   ├── Algorithms: Levenshtein Distance & Campus Synonym Clustering     │
 │   ├── Lifecycle: 180-Day TTL Automated Archival Engine                 │
 │   ├── Security: Two-Factor Handover Protocol (Cryptographic OTP)       │
 │   └── Persistence: Thread-Safe CSV Serialization (RFC 4180 Escaping)   │
 └────────────────────────────────────────────────────────────────────────┘

 🧠 Key Engineering Features & Algorithms
1. Smart Semantic & Fuzzy Matching (No External AI Needed)
Levenshtein Dynamic Programming: Calculates minimum edit distance between tokens to provide typo tolerance (
1.0
−
dist
max
⁡
(
𝐿
1
,
𝐿
2
)
1.0−
max(L
1
	​

,L
2
	​

)
dist
	​

). Handles misspellings like ummbbrella 
↔
↔ Umbrella with 
>
80
%
>80% confidence.
Domain Synonym Clustering: Hardcoded semantic synonym rings tailored for a college campus:
{"laptop", "macbook", "notebook", "thinkpad", "dell"}
{"phone", "iphone", "smartphone", "mobile", "android"}
{"earphones", "airpods", "earbuds", "headphones"}
{"bottle", "sipper", "flask", "thermos", "milton"}
Soft-Token Alignment Scoring: Rather than binary presence (+30), calculates composite similarity across Category, Name, Color, Location, and Date Proximity on a calibrated 0–100 scale.
2. Anti-Fraud Two-Factor Handover Protocol

To prevent unauthorized collections:

Student submits a detailed ownership claim (with optional proof image).
Campus Admin verifies the claim evidence.
System generates a One-Time Cryptographic Handover OTP (e.g., TB-116807) visible only in the claimant's private tracking portal.
When collecting the item, the guard enters the student's OTP:
System validates the token.
Reveals the physical storage location (e.g. Locker #4B, Library Reception).
Transitions item status to RECOVERED.
3. Automated 6-Month TTL (Time-To-Live) Archival Engine

Active lost items older than 180 days (
Δ
days
≥
180
Δ
days
	​

≥180) are automatically converted to ARCHIVED status on startup. This prevents dead items from polluting matching candidate pools while preserving historical records for security audits.

4. Monotonic Primary Keys & Audit Integrity

All items and claims use strictly monotonically incrementing alphanumeric IDs (L001, F001, C001). Deleted records never recycle old IDs, eliminating dangling foreign-key pointers in claims and notifications.

🛠️ Object-Oriented Design Patterns (OOP)
Pattern	Implementation	Purpose
Polymorphism	Item (Abstract Base) 
→
→ LostItem, FoundItem	Unified container management with polymorphic display and type-specific storage/date extensions.
Strategy Pattern	MatchingStrategy interface 
→
→ WeightedMatchingStrategy	Decouples matching logic from the system; allows runtime algorithm swapping without modifying client code.
State Machine	Claim (PENDING 
→
→ VERIFIED 
→
→ COMPLETED / REJECTED)	Enforces strictly valid state transitions during ownership disputes.
Resource Management	std::unique_ptr + Move Semantics	RAII memory safety with zero manual delete calls and no memory leaks.
Separation of Concerns	FileManager (Static Utility)	Complete decoupling of CSV persistence and RFC 4180 escaping from domain models.



TraceBack/
├── app.py                      # FastAPI REST application & C++ subprocess bridge
├── api_main.cpp                # Headless C++ JSON microservice entry point
├── main2.cpp                   # Standalone C++ CLI interactive application
├── traceback_api               # Compiled C++ JSON binary
├── traceback                   # Compiled C++ CLI binary
├── static/
│   └── index.html              # Glassmorphic TailwindCSS single-page web app
├── uploads/                    # Physical directory for user item photos
├── data/                       # CSV persistence layer
│   ├── items.csv               # Serialized lost and found items
│   ├── claims.csv              # Serialized ownership claims with OTPs
│   ├── notifications.csv       # Match alerts
│   ├── notified_pairs.csv      # Match deduplication set
│   └── counters.csv            # Persistent monotonic ID counters
└── include/
    ├── json.hpp                # nlohmann::json modern C++ parser
    ├── models/
    │   ├── Item.h              # Abstract base item with reporterId & imagePath
    │   ├── LostItem.h          # Derived class with lastSeenDate_
    │   ├── FoundItem.h         # Derived class with storageLocation_
    │   ├── Claim.h             # Claim state machine with Handover OTP
    │   └── Notification.h      # Match notification entity
    ├── services/
    │   ├── TraceBackSystem.h   # Core item registry & 180-day TTL engine
    │   ├── MatchingEngine.h    # Levenshtein & Synonym clustering strategy
    │   ├── ClaimService.h      # Claim management & OTP indexing
    │   ├── NotificationServices.h # Notification generator
    │   └── FileManager.h       # RFC 4180 thread-safe CSV persistence
    └── utils/
        └── Utils.h             # String trimming, date validation, console I/O


🚀 Getting Started
Prerequisites
macOS or Linux with clang++ (Apple Clang 14+) or g++ (GCC 9+)
Python 3.9+ with pip
1. Compile the C++ Microservice
bash
clang++ -std=c++17 -Wall -Wextra -I. -o traceback_api api_main.cpp
2. Install Python Dependencies
bash
python3 -m pip install fastapi "uvicorn[standard]" python-multipart
3. Launch the Application
bash
python3 -m uvicorn app:app --reload

Open your browser and navigate to: 👉 http://127.0.0.1:8000

📡 REST API Reference
Method	Endpoint	Description
GET	/api/items	Returns all active and archived campus items.
POST	/api/report-lost	Reports a missing item with optional reference image.
POST	/api/report-found	Reports a found item and custody locker location.
GET	/api/matches/{id}	Runs C++ matching engine for item {id}.
POST	/api/claim	Submits an ownership claim with description proof.
GET	/api/claims/track/{id}	Returns verification status & Handover OTP for claim {id}.
GET	/api/claims	Admin endpoint: lists all pending/verified claims.
POST	/api/admin/verify-claim	Approves claim and generates 6-digit OTP token.
POST	/api/admin/handover	Validates claimant's OTP and reveals item storage locker.
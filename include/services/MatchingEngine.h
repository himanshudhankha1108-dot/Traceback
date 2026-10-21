#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cctype>

#include "include/models/Item.h"
#include "include/models/LostItem.h"
#include "include/models/FoundItem.h"
#include "include/services/TraceBackSystem.h"
#include "include/utils/Utils.h"

using namespace std;

struct MatchResult {
    string         candidateId;
    int            score;
    vector<string> reasons;

    string reasonSummary() const {
        string out;
        for (size_t i = 0; i < reasons.size(); i++) {
            out += "    + " + reasons[i];
            if (i + 1 < reasons.size()) out += '\n';
        }
        return out;
    }
};


// ============================================================
//  SECTION 4 — MATCHING STRATEGY (abstract)
// ============================================================
class MatchingStrategy {
public:
    virtual ~MatchingStrategy() = default;
    virtual MatchResult score(const Item& query,
                              const Item& candidate) const = 0;
};


// ============================================================
//  SECTION 5 — WEIGHTED MATCHING STRATEGY
// ============================================================
// ============================================================
//  SECTION 5 — SMART WEIGHTED MATCHING STRATEGY
//  Features:
//  1. Levenshtein Distance for typo tolerance
//  2. Campus Domain Synonym Clustering for semantic matching
//  3. Soft-token alignment scoring instead of binary matching
// ============================================================
class WeightedMatchingStrategy : public MatchingStrategy {
public:
    static constexpr int HIGH_CONFIDENCE_THRESHOLD = 60;
    static constexpr int REVIEW_THRESHOLD          = 25;

private:
    static string toLower(const string& s) {
        string r = s;
        transform(r.begin(), r.end(), r.begin(),
                  [](unsigned char c){ return tolower(c); });
        return r;
    }

    static vector<string> splitWords(const string& s) {
        vector<string> words;
        string cur;
        for (unsigned char ch : s) {
            if (isalnum(ch)) {
                cur += tolower(ch);
            } else if (!cur.empty()) {
                words.push_back(cur);
                cur.clear();
            }
        }
        if (!cur.empty()) words.push_back(cur);
        return words;
    }

    static bool isStopWord(const string& w) {
        static const vector<string> stops = {
            "a","an","the","in","at","of","and","or",
            "with","on","to","for","is","was","it",
            "found","lost","item","near","by","from","my"
        };
        for (const auto& s : stops) if (s == w) return true;
        return false;
    }

    static vector<string> filterStops(const vector<string>& words) {
        vector<string> out;
        for (const auto& w : words)
            if (!isStopWord(w)) out.push_back(w);
        return out;
    }

    // ---- 1. LEVENSHTEIN DISTANCE (Fuzzy Matching) ----
    static int levenshteinDistance(const string& s1, const string& s2) {
        size_t m = s1.size();
        size_t n = s2.size();
        vector<vector<int>> dp(m + 1, vector<int>(n + 1));

        for (size_t i = 0; i <= m; i++) dp[i][0] = i;
        for (size_t j = 0; j <= n; j++) dp[0][j] = j;

        for (size_t i = 1; i <= m; i++) {
            for (size_t j = 1; j <= n; j++) {
                int cost = (tolower(s1[i - 1]) == tolower(s2[j - 1])) ? 0 : 1;
                dp[i][j] = min({ dp[i - 1][j] + 1,       // deletion
                                 dp[i][j - 1] + 1,       // insertion
                                 dp[i - 1][j - 1] + cost // substitution
                               });
            }
        }
        return dp[m][n];
    }

    // Returns similarity between 0.0 and 1.0 based on edit distance
    static double stringFuzzySimilarity(const string& s1, const string& s2) {
        if (s1 == s2) return 1.0;
        size_t maxLen = max(s1.size(), s2.size());
        if (maxLen == 0) return 1.0;
        int dist = levenshteinDistance(s1, s2);
        return max(0.0, 1.0 - static_cast<double>(dist) / maxLen);
    }

    // ---- 2. SYNONYM CLUSTERING (Semantic Awareness) ----
    static bool areSynonyms(const string& w1, const string& w2) {
        if (w1 == w2) return true;

        static const vector<vector<string>> synonymGroups = {
            {"laptop", "macbook", "notebook", "dell", "hp", "lenovo", "thinkpad", "asus"},
            {"phone", "iphone", "smartphone", "mobile", "cellphone", "android", "samsung", "oneplus", "pixel"},
            {"earphones", "airpods", "headphones", "earbuds", "headset", "tws", "earphone", "headphone"},
            {"bottle", "sipper", "flask", "thermos", "waterbottle", "milton"},
            {"bag", "backpack", "sack", "rucksack", "pouch", "handbag"},
            {"wallet", "purse", "billfold", "moneybag"},
            {"keys", "keychain", "keyring", "keyset"},
            {"watch", "smartwatch", "iwatch", "fitbit", "band"},
            {"glasses", "spectacles", "specs", "sunglasses", "shades"},
            {"charger", "adapter", "cable", "powerbank", "cord"},
            {"id", "card", "identity", "idcard", "dtucard", "studentcard"}
        };

        for (const auto& group : synonymGroups) {
            bool hasW1 = false, hasW2 = false;
            for (const auto& term : group) {
                if (term == w1) hasW1 = true;
                if (term == w2) hasW2 = true;
            }
            if (hasW1 && hasW2) return true;
        }
        return false;
    }

    // ---- 3. SEMANTIC TOKEN SIMILARITY ----
    // Matches each token in list A against the best match in list B
    static double semanticOverlap(const string& textA, const string& textB) {
        auto wa = filterStops(splitWords(textA));
        auto wb = filterStops(splitWords(textB));
        if (wa.empty() || wb.empty()) return 0.0;

        double matchScoreSum = 0.0;

        for (const auto& tokenA : wa) {
            double bestTokenMatch = 0.0;
            for (const auto& tokenB : wb) {
                if (tokenA == tokenB) {
                    bestTokenMatch = max(bestTokenMatch, 1.0);
                } else if (areSynonyms(tokenA, tokenB)) {
                    bestTokenMatch = max(bestTokenMatch, 0.90); // 90% semantic synonym confidence
                } else {
                    double fuzzy = stringFuzzySimilarity(tokenA, tokenB);
                    if (fuzzy >= 0.70) { // Typo threshold
                        bestTokenMatch = max(bestTokenMatch, fuzzy * 0.85);
                    }
                }
            }
            matchScoreSum += bestTokenMatch;
        }

        double denominator = max(wa.size(), wb.size());
        return (denominator == 0.0) ? 0.0 : (matchScoreSum / denominator);
    }

    static int dateToDays(const string& d) {
        if (!Utils::isValidDate(d)) return -1;
        int y = stoi(d.substr(0, 4));
        int m = stoi(d.substr(5, 2));
        int day = stoi(d.substr(8, 2));
        return y * 365 + m * 30 + day;
    }

public:
    MatchResult score(const Item& query, const Item& candidate) const override {
        MatchResult result;
        result.candidateId = candidate.getId();
        result.score       = 0;

        // 1. Category Matching (Exact or Substring)
        if (toLower(query.getCategory()) == toLower(candidate.getCategory())) {
            result.score += 25;
            result.reasons.push_back("Category match: " + candidate.getCategory() + " (+25)");
        } else if (semanticOverlap(query.getCategory(), candidate.getCategory()) >= 0.8) {
            result.score += 20;
            result.reasons.push_back("Category related: " + candidate.getCategory() + " (+20)");
        }

        // 2. Intelligent Name Similarity (Fuzzy + Synonyms)
        {
            double sim = semanticOverlap(query.getName(), candidate.getName());
            int pts = static_cast<int>(sim * 30); // Max 30 points
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Name & Semantic similarity: " + to_string((int)(sim * 100)) +
                    "% (+ " + to_string(pts) + ")");
            }
        }

        // 3. Color Match (Fuzzy match for subtle variations e.g. "dark blue" vs "blue")
        if (toLower(query.getColor()) == toLower(candidate.getColor())) {
            result.score += 15;
            result.reasons.push_back("Color match: " + candidate.getColor() + " (+15)");
        } else {
            double colorSim = semanticOverlap(query.getColor(), candidate.getColor());
            if (colorSim >= 0.5) {
                int cPts = static_cast<int>(colorSim * 12);
                result.score += cPts;
                result.reasons.push_back("Color similarity (+ " + to_string(cPts) + ")");
            }
        }

        // 4. Description Semantic Overlap
        {
            double sim = semanticOverlap(query.getDescription(), candidate.getDescription());
            int pts = static_cast<int>(sim * 15);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Description semantic overlap: " + to_string((int)(sim * 100)) +
                    "% (+ " + to_string(pts) + ")");
            }
        }

        // 5. Location Overlap
        {
            double sim = semanticOverlap(query.getLocation(), candidate.getLocation());
            int pts = static_cast<int>(sim * 10);
            if (pts > 0) {
                result.score += pts;
                result.reasons.push_back("Location proximity: " + to_string((int)(sim * 100)) +
                    "% (+ " + to_string(pts) + ")");
            }
        }

        // 6. Date Proximity
        {
            string qDate = query.getReportDate();
            string cDate = candidate.getReportDate();
            const LostItem* lq = dynamic_cast<const LostItem*>(&query);
            if (lq && Utils::isValidDate(lq->getLastSeenDate()))
                qDate = lq->getLastSeenDate();
            const LostItem* lc = dynamic_cast<const LostItem*>(&candidate);
            if (lc && Utils::isValidDate(lc->getLastSeenDate()))
                cDate = lc->getLastSeenDate();
            int dq = dateToDays(qDate);
            int dc = dateToDays(cDate);
            if (dq >= 0 && dc >= 0) {
                int diff  = abs(dq - dc);
                int bonus = (diff <= 7) ? max(0, 5 - diff) : 0;
                if (bonus > 0) {
                    result.score += bonus;
                    result.reasons.push_back("Date proximity: " + to_string(diff) +
                        " day(s) apart (+" + to_string(bonus) + " bonus)");
                }
            }
        }

        result.score = min(100, max(0, result.score));
        return result;
    }
};


// ============================================================
//  SECTION 6 — MATCHING ENGINE
// ============================================================
class MatchingEngine {
    const MatchingStrategy* strategy_;
public:
    explicit MatchingEngine(const MatchingStrategy* strategy)
        : strategy_(strategy) {}

    vector<MatchResult> findMatches(const Item& query,
                                    const TraceBackSystem& system) const {
        string oppositeType = (query.getType() == "LOST") ? "FOUND" : "LOST";
        vector<const Item*> candidates = system.getItemsByType(oppositeType);
        vector<MatchResult> results;
        for (const Item* candidate : candidates) {
            if (candidate->getId() == query.getId()) continue;
            if (candidate->getStatus() == ItemStatus::ARCHIVED) continue;
            MatchResult r = strategy_->score(query, *candidate);
            if (r.score >= WeightedMatchingStrategy::REVIEW_THRESHOLD)
                results.push_back(r);
        }
        sort(results.begin(), results.end(),
             [](const MatchResult& a, const MatchResult& b){
                 return a.score > b.score;
             });
        return results;
    }
};
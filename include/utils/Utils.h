#pragma once

// ============================================================
//  Utils.h — General console I/O and validation helpers
// ============================================================

#include <iostream>
#include <string>
#include <cctype>
#include <stdexcept>
#include <cstdlib>

namespace Utils {

    inline std::string trim(const std::string& s) {
        int start = 0;
        while (start < (int)s.size() && isspace((unsigned char)s[start]))
            start++;
        int end = (int)s.size() - 1;
        while (end >= start && isspace((unsigned char)s[end]))
            end--;
        if (start > end) return "";
        return s.substr(start, end - start + 1);
    }

    inline void safeLine(std::string& out) {
        if (!getline(std::cin, out)) {
            std::cout << "\n  [!] Input stream closed. Exiting.\n";
            exit(1);
        }
        out = trim(out);
    }

         inline std::string readLine(const std::string& prompt) {
        std::cout << prompt;
        std::string value;
        safeLine(value);
        return value;
    }
    inline std::string readNonEmpty(const std::string& prompt) {
        std::string value;
        while (true) {
            std::cout << prompt;
            safeLine(value);
            if (!value.empty()) return value;
            std::cout << "  [!] This field cannot be empty. Please try again.\n";
        }
    }

    inline int readInt(const std::string& prompt, int minVal, int maxVal) {
        while (true) {
            std::cout << prompt;
            std::string line;
            safeLine(line);
            if (line.empty()) {
                std::cout << "  [!] Please enter a number between "
                          << minVal << " and " << maxVal << ".\n";
                continue;
            }
            try {
                size_t consumed = 0;
                int val = std::stoi(line, &consumed);
                if (consumed != line.size())
                    throw std::invalid_argument("trailing chars");
                if (val < minVal || val > maxVal) {
                    std::cout << "  [!] Choice must be " << minVal
                              << " - " << maxVal << ". Try again.\n";
                    continue;
                }
                return val;
            } catch (...) {
                std::cout << "  [!] \"" << line
                          << "\" is not a valid number. Try again.\n";
            }
        }
    }

    inline bool isValidDate(const std::string& d) {
        if (d.size() != 10) return false;
        if (d[4] != '-' || d[7] != '-') return false;
        for (int i = 0; i < 10; i++) {
            if (i == 4 || i == 7) continue;
            if (!isdigit((unsigned char)d[i])) return false;
        }
        int year  = std::stoi(d.substr(0, 4));
        int month = std::stoi(d.substr(5, 2));
        int day   = std::stoi(d.substr(8, 2));
        return year >= 2000 && month >= 1 && month <= 12
                            && day   >= 1 && day   <= 31;
    }

    inline std::string readDate(const std::string& prompt) {
        while (true) {
            std::cout << prompt;
            std::string d;
            safeLine(d);
            if (isValidDate(d)) return d;
            std::cout << "  [!] Invalid date. Use YYYY-MM-DD (e.g., 2026-10-10).\n";
        }
    }

    inline void printLine(char ch = '-', int width = 62) {
        std::cout << std::string(width, ch) << '\n';
    }

    inline void printHeader(const std::string& title) {
        std::cout << '\n';
        printLine('=');
        std::cout << "  " << title << '\n';
        printLine('=');
    }

    inline void printSuccess(const std::string& msg) { std::cout << "\n  [OK]  " << msg << '\n'; }
    inline void printError  (const std::string& msg) { std::cout << "\n  [ERR] " << msg << '\n'; }

} // namespace Utils
#include "MatchLogger.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

// ─────────────────────────────────────────────────────────────────────────────
//  Timestamp helpers
// ─────────────────────────────────────────────────────────────────────────────

std::string MatchLogger::currentTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream ss;
    ss << std::setfill('0')
       << std::setw(4) << (tm.tm_year + 1900) << '-'
       << std::setw(2) << (tm.tm_mon  + 1)    << '-'
       << std::setw(2) <<  tm.tm_mday          << ' '
       << std::setw(2) <<  tm.tm_hour          << ':'
       << std::setw(2) <<  tm.tm_min           << ':'
       << std::setw(2) <<  tm.tm_sec;
    return ss.str();
}

std::string MatchLogger::filenameTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream ss;
    ss << std::setfill('0')
       << std::setw(4) << (tm.tm_year + 1900) << '-'
       << std::setw(2) << (tm.tm_mon  + 1)    << '-'
       << std::setw(2) <<  tm.tm_mday          << '_'
       << std::setw(2) <<  tm.tm_hour          << '-'
       << std::setw(2) <<  tm.tm_min           << '-'
       << std::setw(2) <<  tm.tm_sec;
    return ss.str();
}

bool MatchLogger::ensureDir(const std::string& path) {
#ifdef _WIN32
    int ret = _mkdir(path.c_str());
    (void)ret;
#else
    mkdir(path.c_str(), 0755);
#endif
    struct stat st{};
    return stat(path.c_str(), &st) == 0;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Public interface
// ─────────────────────────────────────────────────────────────────────────────

void MatchLogger::startGame(int engineDepth) {
    moves.clear();
    depth          = engineDepth;
    startTimestamp = currentTimestamp();
}

void MatchLogger::recordMove(const std::string& san, bool isWhite) {
    if (isWhite) {
        moves.push_back({ san, "" });
    } else {
        if (!moves.empty()) {
            moves.back().black = san;
        } else {
            moves.push_back({ "...", san });
        }
    }
}

std::string MatchLogger::finishGame(const std::string& result) {
    ensureDir("matches");

    std::string filename = "matches/match_" + filenameTimestamp() + ".txt";
    std::ofstream out(filename);
    if (!out.is_open()) return "";

    // ── Header ───────────────────────────────────────────────────────────
    out << "================================================\n";
    out << "  CHESS ENGINE — MATCH RECORD\n";
    out << "================================================\n";
    out << "Date       : " << startTimestamp << "\n";
    out << "White      : Human\n";
    out << "Black      : Engine (Alpha-Beta, depth " << depth << ")\n";
    out << "Result     : " << result << "\n";
    out << "Total moves: " << moves.size() << "\n";
    out << "------------------------------------------------\n\n";

    // ── Move list ─────────────────────────────────────────────────────────
    out << std::left;
    out << std::setw(6)  << "#"
        << std::setw(12) << "White"
        << std::setw(12) << "Black"
        << "\n";
    out << "-------------------------------\n";

    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        std::string num = std::to_string(i + 1) + ".";
        out << std::setw(6)  << num
            << std::setw(12) << (moves[i].white.empty() ? "..." : moves[i].white)
            << std::setw(12) << moves[i].black
            << "\n";
    }

    out << "\n================================================\n";
    out << "Result: " << result << "\n";
    out << "================================================\n";
    out.close();

    return filename;
}

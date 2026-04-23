#pragma once
#include <string>
#include <vector>

// ─────────────────────────────────────────────────────────────────────────────
//  MatchLogger — saves completed game records to the matches/ folder.
//
//  Each game gets its own text file named:
//    matches/match_YYYY-MM-DD_HH-MM-SS.txt
//
//  The file contains a header (date, result, engine depth) and the full
//  move list in two-column scoresheet format, e.g.:
//    1.  e4        e5
//    2.  Nf3       Nc6
//    ...
//    Result: White wins by checkmate
// ─────────────────────────────────────────────────────────────────────────────

class MatchLogger {
public:
    // Call once at the start of each game
    void startGame(int engineDepth);

    // Call after every half-move; isWhite = true if the move was White's
    void recordMove(const std::string& san, bool isWhite);

    // Call when the game ends; result is a human-readable string
    // e.g. "White wins by checkmate", "Draw by stalemate"
    // Returns the path of the saved file, or "" on failure.
    std::string finishGame(const std::string& result);

private:
    struct HalfMove { std::string white, black; };
    std::vector<HalfMove> moves;
    std::string           startTimestamp;
    int                   depth = 4;

    static std::string currentTimestamp();   // "YYYY-MM-DD HH:MM:SS"
    static std::string filenameTimestamp();  // "YYYY-MM-DD_HH-MM-SS"
    static bool        ensureDir(const std::string& path);
};

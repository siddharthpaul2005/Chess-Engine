#pragma once
#include "Types.h"
#include <array>
#include <vector>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
//  Board representations
// ─────────────────────────────────────────────────────────────────────────────

class Board {
public:
    Board();
    void reset();                                // Set up starting position
    void loadFEN(const std::string& fen);        // Parse a FEN string

    // ── Piece access ─────────────────────────────────────────────────────────
    Piece& at(Square s)             { return cells[s.rank][s.file]; }
    const Piece& at(Square s) const { return cells[s.rank][s.file]; }
    Piece& at(int r, int f)         { return cells[r][f]; }
    const Piece& at(int r, int f) const { return cells[r][f]; }

    void placePiece(Square s, Piece p)           { cells[s.rank][s.file] = p; }
    void removePiece(Square s)                   { cells[s.rank][s.file] = {}; }

    // ── State ────────────────────────────────────────────────────────────────
    Color         sideToMove      = Color::WHITE;
    uint8_t       castlingRights  = CASTLE_WK | CASTLE_WQ | CASTLE_BK | CASTLE_BQ;
    Square        enPassantSquare = {-1,-1};   // target square (the pawn that can be captured)
    int           halfMoveClock   = 0;         // for 50-move rule
    int           fullMoveNumber  = 1;

    // ── King locations (cached) ───────────────────────────────────────────────
    Square whiteKing = {0, 4};
    Square blackKing = {7, 4};
    Square& kingSquare(Color c) { return (c == Color::WHITE) ? whiteKing : blackKing; }
    const Square& kingSquare(Color c) const { return (c == Color::WHITE) ? whiteKing : blackKing; }

    // ── Move application ─────────────────────────────────────────────────────
    // Applies move and returns undo info (all captured / moved data)
    struct UndoInfo {
        Piece     captured;
        Square    capturedSquare;
        Square    enPassantPrev;
        uint8_t   castlingPrev;
        int       halfMovePrev;
        Square    rookFrom;
        Square    rookTo;
        bool      wasCastleMove;
        Square    kingFrom;   // only set for castles
    };
    UndoInfo applyMove(const Move& m);
    void     undoMove (const Move& m, const UndoInfo& ui);

    // ── Utilities ────────────────────────────────────────────────────────────
    bool isSquareAttacked(Square s, Color byColor) const;
    bool isInCheck(Color c) const { return isSquareAttacked(kingSquare(c), opponent(c)); }

    // For draw by insufficient material
    bool hasInsufficientMaterial() const;

    // Zobrist hash (for draw-by-repetition detection)
    uint64_t zobristHash() const;

    // Pretty-print for debugging
    void print() const;

private:
    std::array<std::array<Piece, 8>, 8> cells;   // [rank][file]

    // Initialise Zobrist tables once
    static bool     zobristInit;
    static uint64_t zobristPiece[2][7][8][8];   // [color][type][rank][file]
    static uint64_t zobristSide;
    static uint64_t zobristCastle[16];
    static uint64_t zobristEP[8];
    static void initZobrist();
};

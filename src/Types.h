#pragma once
#include <cstdint>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
//  Piece types and colours
// ─────────────────────────────────────────────────────────────────────────────

enum class PieceType : uint8_t {
    NONE   = 0,
    PAWN   = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK   = 4,
    QUEEN  = 5,
    KING   = 6
};

enum class Color : uint8_t {
    NONE  = 0,
    WHITE = 1,
    BLACK = 2
};

inline Color opponent(Color c) {
    return (c == Color::WHITE) ? Color::BLACK : Color::WHITE;
}

// ─────────────────────────────────────────────────────────────────────────────
//  A single piece on the board
// ─────────────────────────────────────────────────────────────────────────────

struct Piece {
    PieceType type  = PieceType::NONE;
    Color     color = Color::NONE;

    bool isEmpty() const { return type == PieceType::NONE; }
    bool operator==(const Piece& o) const { return type == o.type && color == o.color; }
    bool operator!=(const Piece& o) const { return !(*this == o); }
};

// ─────────────────────────────────────────────────────────────────────────────
//  Square coordinates  (rank 0 = row 1 for White, file 0 = column A)
// ─────────────────────────────────────────────────────────────────────────────

struct Square {
    int8_t rank = -1;   // 0-7
    int8_t file = -1;   // 0-7

    bool isValid() const { return rank >= 0 && rank < 8 && file >= 0 && file < 8; }
    bool operator==(const Square& o) const { return rank == o.rank && file == o.file; }
    bool operator!=(const Square& o) const { return !(*this == o); }

    std::string toString() const {
        if (!isValid()) return "--";
        return std::string(1, static_cast<char>('a' + file)) + static_cast<char>('1' + rank);
    }
};

inline Square makeSquare(int rank, int file) { return { static_cast<int8_t>(rank), static_cast<int8_t>(file) }; }

// ─────────────────────────────────────────────────────────────────────────────
//  A chess move
// ─────────────────────────────────────────────────────────────────────────────

struct Move {
    Square    from;
    Square    to;
    PieceType promotion = PieceType::NONE;   // only set for pawn promotions

    bool isNull() const { return !from.isValid(); }
    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promotion == o.promotion;
    }
};

inline Move nullMove() { return { {-1,-1}, {-1,-1} }; }

// ─────────────────────────────────────────────────────────────────────────────
//  Game state flags
// ─────────────────────────────────────────────────────────────────────────────

enum class GameState {
    PLAYING,
    CHECK,
    CHECKMATE,
    STALEMATE,
    DRAW_50_MOVE,
    DRAW_REPETITION,
    DRAW_INSUFFICIENT
};

// ─────────────────────────────────────────────────────────────────────────────
//  Castling rights bitmask
// ─────────────────────────────────────────────────────────────────────────────

enum CastlingRights : uint8_t {
    CASTLE_NONE   = 0,
    CASTLE_WK     = 1,   // White king-side
    CASTLE_WQ     = 2,   // White queen-side
    CASTLE_BK     = 4,   // Black king-side
    CASTLE_BQ     = 8    // Black queen-side
};

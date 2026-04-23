#pragma once
#include "Board.h"
#include "MoveGenerator.h"
#include <unordered_map>
#include <vector>

// ─────────────────────────────────────────────────────────────────────────────
//  Evaluation + Alpha-Beta search engine
// ─────────────────────────────────────────────────────────────────────────────

class Engine {
public:
    explicit Engine(int depth = 4) : searchDepth(depth) {}

    // Return the best move for the current side to move
    Move getBestMove(Board& board);

    // Static evaluation of a position (positive = good for White)
    static int evaluate(const Board& board);

    int searchDepth;
    int nodesSearched = 0;   // diagnostic counter

private:
    int alphaBeta(Board& board, int depth, int alpha, int beta);

    // Transposition table entry
    struct TTEntry {
        uint64_t hash  = 0;
        int      depth = 0;
        int      score = 0;
        enum Flag { EXACT, ALPHA, BETA } flag = EXACT;
        Move     best;
    };
    static constexpr size_t TT_SIZE = 1 << 20;   // 1M entries
    std::vector<TTEntry> tt;

    // Move ordering: score a move for sorting (higher = search first)
    static int moveScore(const Board& board, const Move& m);

    // Quiescence search to avoid horizon effect
    int quiesce(Board& board, int alpha, int beta);
};

// ─────────────────────────────────────────────────────────────────────────────
//  Piece-square tables (used by evaluate)  – from White's perspective
//  Index: [rank][file]  rank 0 = rank 1, rank 7 = rank 8
// ─────────────────────────────────────────────────────────────────────────────

namespace PST {
    extern const int PAWN[8][8];
    extern const int KNIGHT[8][8];
    extern const int BISHOP[8][8];
    extern const int ROOK[8][8];
    extern const int QUEEN[8][8];
    extern const int KING_MIDDLE[8][8];
    extern const int KING_END[8][8];

    int get(PieceType t, Color c, Square sq, bool endgame = false);
}

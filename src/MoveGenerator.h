#pragma once
#include "Board.h"
#include <vector>

// ─────────────────────────────────────────────────────────────────────────────
//  Move generator – produces all pseudo-legal and then filters legal moves
// ─────────────────────────────────────────────────────────────────────────────

class MoveGenerator {
public:
    // Returns all LEGAL moves for the side to move
    static std::vector<Move> generateLegalMoves(Board& board);

    // Quick check: does the side to move have at least one legal move?
    static bool hasLegalMove(Board& board);

private:
    static void generatePseudoLegal(const Board& board, Color color,
                                    std::vector<Move>& moves);

    static void addPawnMoves   (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addKnightMoves (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addBishopMoves (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addRookMoves   (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addQueenMoves  (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addKingMoves   (const Board& b, Square sq, Color c, std::vector<Move>& m);
    static void addCastleMoves (const Board& b, Color c, std::vector<Move>& m);

    static void addPromotions  (Square from, Square to, std::vector<Move>& m);
};

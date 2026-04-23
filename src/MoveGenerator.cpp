#include "MoveGenerator.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Public interface
// ─────────────────────────────────────────────────────────────────────────────

std::vector<Move> MoveGenerator::generateLegalMoves(Board& board) {
    Color color = board.sideToMove;
    std::vector<Move> pseudo, legal;
    pseudo.reserve(64);
    generatePseudoLegal(board, color, pseudo);

    for (const Move& m : pseudo) {
        Board::UndoInfo ui = board.applyMove(m);
        // After applying the move, it is the opponent's turn.
        // We need to verify that OUR king is not in check.
        if (!board.isInCheck(color)) {
            legal.push_back(m);
        }
        board.undoMove(m, ui);
    }
    return legal;
}

bool MoveGenerator::hasLegalMove(Board& board) {
    Color color = board.sideToMove;
    std::vector<Move> pseudo;
    pseudo.reserve(64);
    generatePseudoLegal(board, color, pseudo);

    for (const Move& m : pseudo) {
        Board::UndoInfo ui = board.applyMove(m);
        bool legal = !board.isInCheck(color);
        board.undoMove(m, ui);
        if (legal) return true;
    }
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Pseudo-legal generation dispatcher
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::generatePseudoLegal(const Board& board, Color color,
                                        std::vector<Move>& moves) {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            Square sq = makeSquare(r, f);
            const Piece& p = board.at(sq);
            if (p.color != color) continue;
            switch (p.type) {
                case PieceType::PAWN:   addPawnMoves  (board, sq, color, moves); break;
                case PieceType::KNIGHT: addKnightMoves(board, sq, color, moves); break;
                case PieceType::BISHOP: addBishopMoves(board, sq, color, moves); break;
                case PieceType::ROOK:   addRookMoves  (board, sq, color, moves); break;
                case PieceType::QUEEN:  addQueenMoves (board, sq, color, moves); break;
                case PieceType::KING:
                    addKingMoves  (board, sq, color, moves);
                    addCastleMoves(board, color, moves);
                    break;
                default: break;
            }
        }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Promotion helper
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::addPromotions(Square from, Square to, std::vector<Move>& moves) {
    for (auto pt : { PieceType::QUEEN, PieceType::ROOK,
                     PieceType::BISHOP, PieceType::KNIGHT }) {
        moves.push_back({ from, to, pt });
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  PAWN moves
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::addPawnMoves(const Board& b, Square sq, Color c,
                                 std::vector<Move>& moves) {
    int dir       = (c == Color::WHITE) ? 1 : -1;
    int startRank = (c == Color::WHITE) ? 1 : 6;
    int promRank  = (c == Color::WHITE) ? 7 : 0;
    int r = sq.rank, f = sq.file;

    // ── Forward one step ────────────────────────────────────────────────
    int nr = r + dir;
    if (nr >= 0 && nr < 8 && b.at(nr, f).isEmpty()) {
        Square to = makeSquare(nr, f);
        if (nr == promRank) addPromotions(sq, to, moves);
        else moves.push_back({ sq, to });

        // ── Forward two steps (from starting rank) ───────────────────────
        if (r == startRank) {
            int nr2 = r + 2*dir;
            if (b.at(nr2, f).isEmpty()) {
                moves.push_back({ sq, makeSquare(nr2, f) });
            }
        }
    }

    // ── Diagonal captures ────────────────────────────────────────────────
    for (int df : {-1, 1}) {
        int nf = f + df;
        if (nf < 0 || nf > 7) continue;
        Square to = makeSquare(nr, nf);
        // Normal capture
        if (!b.at(to).isEmpty() && b.at(to).color != c) {
            if (nr == promRank) addPromotions(sq, to, moves);
            else moves.push_back({ sq, to });
        }
        // En passant
        if (to == b.enPassantSquare) {
            moves.push_back({ sq, to });
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  KNIGHT moves
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::addKnightMoves(const Board& b, Square sq, Color c,
                                   std::vector<Move>& moves) {
    static const int dr[] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int df[] = {-1, 1,-2, 2,-2, 2,-1, 1};
    for (int i = 0; i < 8; ++i) {
        int nr = sq.rank + dr[i], nf = sq.file + df[i];
        if (nr < 0 || nr > 7 || nf < 0 || nf > 7) continue;
        if (b.at(nr, nf).color == c) continue;
        moves.push_back({ sq, makeSquare(nr, nf) });
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Sliding moves helper
// ─────────────────────────────────────────────────────────────────────────────

static void addSliding(const Board& b, Square sq, Color c,
                       const int* drs, const int* dfs, int dirs,
                       std::vector<Move>& moves) {
    for (int d = 0; d < dirs; ++d) {
        int nr = sq.rank + drs[d], nf = sq.file + dfs[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            const Piece& target = b.at(nr, nf);
            if (target.color == c) break;
            moves.push_back({ sq, makeSquare(nr, nf) });
            if (!target.isEmpty()) break;   // capture, stop sliding
            nr += drs[d]; nf += dfs[d];
        }
    }
}

void MoveGenerator::addBishopMoves(const Board& b, Square sq, Color c,
                                   std::vector<Move>& moves) {
    static const int dr[] = {-1,-1, 1, 1};
    static const int df[] = {-1, 1,-1, 1};
    addSliding(b, sq, c, dr, df, 4, moves);
}

void MoveGenerator::addRookMoves(const Board& b, Square sq, Color c,
                                 std::vector<Move>& moves) {
    static const int dr[] = {-1, 1, 0, 0};
    static const int df[] = { 0, 0,-1, 1};
    addSliding(b, sq, c, dr, df, 4, moves);
}

void MoveGenerator::addQueenMoves(const Board& b, Square sq, Color c,
                                  std::vector<Move>& moves) {
    static const int dr[] = {-1,-1, 1, 1,-1, 1, 0, 0};
    static const int df[] = {-1, 1,-1, 1, 0, 0,-1, 1};
    addSliding(b, sq, c, dr, df, 8, moves);
}

// ─────────────────────────────────────────────────────────────────────────────
//  KING moves (non-castle)
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::addKingMoves(const Board& b, Square sq, Color c,
                                 std::vector<Move>& moves) {
    for (int dr = -1; dr <= 1; ++dr)
        for (int df = -1; df <= 1; ++df) {
            if (dr == 0 && df == 0) continue;
            int nr = sq.rank + dr, nf = sq.file + df;
            if (nr < 0 || nr > 7 || nf < 0 || nf > 7) continue;
            if (b.at(nr, nf).color == c) continue;
            moves.push_back({ sq, makeSquare(nr, nf) });
        }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Castling
// ─────────────────────────────────────────────────────────────────────────────

void MoveGenerator::addCastleMoves(const Board& b, Color c,
                                   std::vector<Move>& moves) {
    int     backRank   = (c == Color::WHITE) ? 0 : 7;
    uint8_t kside      = (c == Color::WHITE) ? CASTLE_WK : CASTLE_BK;
    uint8_t qside      = (c == Color::WHITE) ? CASTLE_WQ : CASTLE_BQ;
    Color   opp        = opponent(c);
    Square  kingSq     = b.kingSquare(c);

    // King must not be in check
    if (b.isSquareAttacked(kingSq, opp)) return;

    // King-side castling
    if (b.castlingRights & kside) {
        // Squares between king and rook must be empty
        if (b.at(backRank, 5).isEmpty() && b.at(backRank, 6).isEmpty()) {
            // King must not pass through or land on attacked square
            if (!b.isSquareAttacked(makeSquare(backRank, 5), opp) &&
                !b.isSquareAttacked(makeSquare(backRank, 6), opp)) {
                moves.push_back({ kingSq, makeSquare(backRank, 6) });
            }
        }
    }

    // Queen-side castling
    if (b.castlingRights & qside) {
        if (b.at(backRank, 1).isEmpty() &&
            b.at(backRank, 2).isEmpty() &&
            b.at(backRank, 3).isEmpty()) {
            if (!b.isSquareAttacked(makeSquare(backRank, 3), opp) &&
                !b.isSquareAttacked(makeSquare(backRank, 2), opp)) {
                moves.push_back({ kingSq, makeSquare(backRank, 2) });
            }
        }
    }
}

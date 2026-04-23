#include "Engine.h"
#include <algorithm>
#include <climits>

// ─────────────────────────────────────────────────────────────────────────────
//  Piece values (centipawns)
// ─────────────────────────────────────────────────────────────────────────────

static constexpr int PIECE_VALUE[] = { 0, 100, 320, 330, 500, 900, 20000 };

// ─────────────────────────────────────────────────────────────────────────────
//  Piece-square tables (White's perspective; rank 0 = White's back rank)
// ─────────────────────────────────────────────────────────────────────────────

namespace PST {

const int PAWN[8][8] = {
    {  0,  0,  0,  0,  0,  0,  0,  0 },
    { 50, 50, 50, 50, 50, 50, 50, 50 },
    { 10, 10, 20, 30, 30, 20, 10, 10 },
    {  5,  5, 10, 25, 25, 10,  5,  5 },
    {  0,  0,  0, 20, 20,  0,  0,  0 },
    {  5, -5,-10,  0,  0,-10, -5,  5 },
    {  5, 10, 10,-20,-20, 10, 10,  5 },
    {  0,  0,  0,  0,  0,  0,  0,  0 }
};

const int KNIGHT[8][8] = {
    { -50,-40,-30,-30,-30,-30,-40,-50 },
    { -40,-20,  0,  0,  0,  0,-20,-40 },
    { -30,  0, 10, 15, 15, 10,  0,-30 },
    { -30,  5, 15, 20, 20, 15,  5,-30 },
    { -30,  0, 15, 20, 20, 15,  0,-30 },
    { -30,  5, 10, 15, 15, 10,  5,-30 },
    { -40,-20,  0,  5,  5,  0,-20,-40 },
    { -50,-40,-30,-30,-30,-30,-40,-50 }
};

const int BISHOP[8][8] = {
    { -20,-10,-10,-10,-10,-10,-10,-20 },
    { -10,  0,  0,  0,  0,  0,  0,-10 },
    { -10,  0,  5, 10, 10,  5,  0,-10 },
    { -10,  5,  5, 10, 10,  5,  5,-10 },
    { -10,  0, 10, 10, 10, 10,  0,-10 },
    { -10, 10, 10, 10, 10, 10, 10,-10 },
    { -10,  5,  0,  0,  0,  0,  5,-10 },
    { -20,-10,-10,-10,-10,-10,-10,-20 }
};

const int ROOK[8][8] = {
    {  0,  0,  0,  0,  0,  0,  0,  0 },
    {  5, 10, 10, 10, 10, 10, 10,  5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    {  0,  0,  0,  5,  5,  0,  0,  0 }
};

const int QUEEN[8][8] = {
    { -20,-10,-10, -5, -5,-10,-10,-20 },
    { -10,  0,  0,  0,  0,  0,  0,-10 },
    { -10,  0,  5,  5,  5,  5,  0,-10 },
    {  -5,  0,  5,  5,  5,  5,  0, -5 },
    {   0,  0,  5,  5,  5,  5,  0, -5 },
    { -10,  5,  5,  5,  5,  5,  0,-10 },
    { -10,  0,  5,  0,  0,  0,  0,-10 },
    { -20,-10,-10, -5, -5,-10,-10,-20 }
};

const int KING_MIDDLE[8][8] = {
    { -30,-40,-40,-50,-50,-40,-40,-30 },
    { -30,-40,-40,-50,-50,-40,-40,-30 },
    { -30,-40,-40,-50,-50,-40,-40,-30 },
    { -30,-40,-40,-50,-50,-40,-40,-30 },
    { -20,-30,-30,-40,-40,-30,-30,-20 },
    { -10,-20,-20,-20,-20,-20,-20,-10 },
    {  20, 20,  0,  0,  0,  0, 20, 20 },
    {  20, 30, 10,  0,  0, 10, 30, 20 }
};

const int KING_END[8][8] = {
    { -50,-40,-30,-20,-20,-30,-40,-50 },
    { -30,-20,-10,  0,  0,-10,-20,-30 },
    { -30,-10, 20, 30, 30, 20,-10,-30 },
    { -30,-10, 30, 40, 40, 30,-10,-30 },
    { -30,-10, 30, 40, 40, 30,-10,-30 },
    { -30,-10, 20, 30, 30, 20,-10,-30 },
    { -30,-30,  0,  0,  0,  0,-30,-30 },
    { -50,-30,-30,-30,-30,-30,-30,-50 }
};

int get(PieceType t, Color c, Square sq, bool endgame) {
    // For Black, mirror the rank
    int r = (c == Color::WHITE) ? sq.rank : (7 - sq.rank);
    int f = sq.file;
    switch (t) {
        case PieceType::PAWN:   return PAWN[r][f];
        case PieceType::KNIGHT: return KNIGHT[r][f];
        case PieceType::BISHOP: return BISHOP[r][f];
        case PieceType::ROOK:   return ROOK[r][f];
        case PieceType::QUEEN:  return QUEEN[r][f];
        case PieceType::KING:   return endgame ? KING_END[r][f] : KING_MIDDLE[r][f];
        default: return 0;
    }
}

} // namespace PST

// ─────────────────────────────────────────────────────────────────────────────
//  Static evaluation
// ─────────────────────────────────────────────────────────────────────────────

int Engine::evaluate(const Board& board) {
    // Detect rough endgame (no queens or both sides lose most material)
    int totalMaterial = 0;
    int score = 0;
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            const Piece& p = board.at(r, f);
            if (p.isEmpty()) continue;
            totalMaterial += PIECE_VALUE[static_cast<int>(p.type)];
        }
    bool endgame = (totalMaterial < 2 * PIECE_VALUE[5]);   // less than 2 queens worth

    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            const Piece& p = board.at(r, f);
            if (p.isEmpty()) continue;
            Square sq = makeSquare(r, f);
            int val = PIECE_VALUE[static_cast<int>(p.type)];
            int pst = PST::get(p.type, p.color, sq, endgame);
            int contribution = val + pst;
            if (p.color == Color::WHITE) score += contribution;
            else                          score -= contribution;
        }

    // Mobility bonus (number of legal moves)
    // NOTE: this is expensive; we skip it for performance and rely on PST

    return score;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Move ordering heuristic
// ─────────────────────────────────────────────────────────────────────────────

int Engine::moveScore(const Board& board, const Move& m) {
    int s = 0;
    const Piece& moving  = board.at(m.from);
    const Piece& target  = board.at(m.to);
    // MVV-LVA: capture high-value with low-value piece first
    if (!target.isEmpty()) {
        s += 10 * PIECE_VALUE[static_cast<int>(target.type)]
               - PIECE_VALUE[static_cast<int>(moving.type)];
    }
    // Promotion is great
    if (m.promotion == PieceType::QUEEN) s += 900;
    // PST improvement
    s += PST::get(moving.type, moving.color, m.to)
       - PST::get(moving.type, moving.color, m.from);
    return s;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Quiescence search
// ─────────────────────────────────────────────────────────────────────────────

int Engine::quiesce(Board& board, int alpha, int beta) {
    int standPat = evaluate(board);
    if (board.sideToMove == Color::BLACK) standPat = -standPat;

    if (standPat >= beta) return beta;
    if (standPat > alpha) alpha = standPat;

    // Generate capture-only moves
    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
    // Sort by move score descending
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b2){
        return moveScore(board, a) > moveScore(board, b2);
    });

    for (const Move& m : moves) {
        bool isCapture = !board.at(m.to).isEmpty() ||
                         (board.at(m.from).type == PieceType::PAWN &&
                          m.to == board.enPassantSquare);
        bool isPromo   = (m.promotion != PieceType::NONE);
        if (!isCapture && !isPromo) continue;

        ++nodesSearched;
        auto ui = board.applyMove(m);
        int score = -quiesce(board, -beta, -alpha);
        board.undoMove(m, ui);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Alpha-Beta with transposition table
// ─────────────────────────────────────────────────────────────────────────────

int Engine::alphaBeta(Board& board, int depth, int alpha, int beta) {
    uint64_t hash = board.zobristHash();
    size_t   idx  = hash % TT_SIZE;
    TTEntry& entry = tt[idx];

    // TT lookup
    if (entry.hash == hash && entry.depth >= depth) {
        if (entry.flag == TTEntry::EXACT)      return entry.score;
        if (entry.flag == TTEntry::ALPHA && entry.score <= alpha) return alpha;
        if (entry.flag == TTEntry::BETA  && entry.score >= beta)  return beta;
    }

    if (depth == 0) return quiesce(board, alpha, beta);

    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);

    if (moves.empty()) {
        if (board.isInCheck(board.sideToMove)) {
            // Checkmate – return a large negative score; further from root = worse
            return -20000 + (searchDepth - depth);
        }
        return 0;   // Stalemate
    }

    // Sort moves for better pruning
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b2){
        return moveScore(board, a) > moveScore(board, b2);
    });

    int      origAlpha = alpha;
    Move     bestMove  = moves[0];
    int      best      = -30000;

    for (const Move& m : moves) {
        ++nodesSearched;
        auto ui = board.applyMove(m);
        int score = -alphaBeta(board, depth - 1, -beta, -alpha);
        board.undoMove(m, ui);

        if (score > best) { best = score; bestMove = m; }
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;   // cut-off
    }

    // Store in TT
    TTEntry newEntry;
    newEntry.hash  = hash;
    newEntry.depth = depth;
    newEntry.score = best;
    newEntry.best  = bestMove;
    if (best <= origAlpha) newEntry.flag = TTEntry::ALPHA;
    else if (best >= beta) newEntry.flag = TTEntry::BETA;
    else                   newEntry.flag = TTEntry::EXACT;
    tt[idx] = newEntry;

    return best;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Public: getBestMove
// ─────────────────────────────────────────────────────────────────────────────

Move Engine::getBestMove(Board& board) {
    nodesSearched = 0;
    if (tt.empty()) tt.resize(TT_SIZE);

    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
    if (moves.empty()) return nullMove();

    // Sort moves for initial ordering
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b){
        return moveScore(board, a) > moveScore(board, b);
    });

    int  best       = -30000;
    Move bestMove   = moves[0];
    int  alpha      = -30000, beta = 30000;

    for (const Move& m : moves) {
        ++nodesSearched;
        auto ui = board.applyMove(m);
        int score = -alphaBeta(board, searchDepth - 1, -beta, -alpha);
        board.undoMove(m, ui);

        if (score > best) { best = score; bestMove = m; }
        if (score > alpha) alpha = score;
    }

    return bestMove;
}

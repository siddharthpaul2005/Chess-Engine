#include "Board.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <ctime>

// ─────────────────────────────────────────────────────────────────────────────
//  Zobrist hash tables – static initialisation
// ─────────────────────────────────────────────────────────────────────────────

bool     Board::zobristInit          = false;
uint64_t Board::zobristPiece[2][7][8][8] = {};
uint64_t Board::zobristSide          = 0;
uint64_t Board::zobristCastle[16]    = {};
uint64_t Board::zobristEP[8]         = {};

void Board::initZobrist() {
    if (zobristInit) return;
    zobristInit = true;
    srand(0x3A4F5E6C);   // fixed seed → deterministic hashes
    auto rnd = []() -> uint64_t {
        return  ((uint64_t)rand() << 48) ^ ((uint64_t)rand() << 32)
              ^ ((uint64_t)rand() << 16) ^ ((uint64_t)rand());
    };
    for (int c = 0; c < 2; ++c)
        for (int t = 0; t < 7; ++t)
            for (int r = 0; r < 8; ++r)
                for (int f = 0; f < 8; ++f)
                    zobristPiece[c][t][r][f] = rnd();
    zobristSide = rnd();
    for (int i = 0; i < 16; ++i) zobristCastle[i] = rnd();
    for (int i = 0; i < 8;  ++i) zobristEP[i] = rnd();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Constructor / reset
// ─────────────────────────────────────────────────────────────────────────────

Board::Board() {
    initZobrist();
    reset();
}

void Board::reset() {
    loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

// ─────────────────────────────────────────────────────────────────────────────
//  FEN parser
// ─────────────────────────────────────────────────────────────────────────────

static PieceType charToPiece(char c) {
    switch (tolower(c)) {
        case 'p': return PieceType::PAWN;
        case 'n': return PieceType::KNIGHT;
        case 'b': return PieceType::BISHOP;
        case 'r': return PieceType::ROOK;
        case 'q': return PieceType::QUEEN;
        case 'k': return PieceType::KING;
        default:  return PieceType::NONE;
    }
}

void Board::loadFEN(const std::string& fen) {
    // Clear board
    for (auto& row : cells) for (auto& c : row) c = {};
    enPassantSquare = {-1,-1};
    castlingRights  = CASTLE_NONE;
    halfMoveClock   = 0;
    fullMoveNumber  = 1;

    std::istringstream ss(fen);
    std::string ranks, side, castle, ep, hm, fm;
    ss >> ranks >> side >> castle >> ep >> hm >> fm;

    // Piece placement (FEN rank 8 = rank index 7 in our array)
    int rank = 7, file = 0;
    for (char ch : ranks) {
        if (ch == '/') { --rank; file = 0; }
        else if (isdigit(ch)) { file += ch - '0'; }
        else {
            Piece p;
            p.type  = charToPiece(ch);
            p.color = isupper(ch) ? Color::WHITE : Color::BLACK;
            cells[rank][file] = p;
            if (p.type == PieceType::KING) {
                if (p.color == Color::WHITE) whiteKing = makeSquare(rank, file);
                else                         blackKing = makeSquare(rank, file);
            }
            ++file;
        }
    }

    sideToMove = (side == "b") ? Color::BLACK : Color::WHITE;

    for (char ch : castle) {
        switch (ch) {
            case 'K': castlingRights |= CASTLE_WK; break;
            case 'Q': castlingRights |= CASTLE_WQ; break;
            case 'k': castlingRights |= CASTLE_BK; break;
            case 'q': castlingRights |= CASTLE_BQ; break;
        }
    }

    if (ep != "-" && ep.size() == 2) {
        enPassantSquare = makeSquare(ep[1] - '1', ep[0] - 'a');
    }

    if (!hm.empty()) halfMoveClock  = std::stoi(hm);
    if (!fm.empty()) fullMoveNumber = std::stoi(fm);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Attack detection
// ─────────────────────────────────────────────────────────────────────────────

bool Board::isSquareAttacked(Square sq, Color byColor) const {
    int r = sq.rank, f = sq.file;

    // ── Pawn attacks ────────────────────────────────────────────────────
    int pDir = (byColor == Color::WHITE) ? 1 : -1;
    // A pawn of byColor attacks this square from rank (r - pDir)
    int pr = r - pDir;
    if (pr >= 0 && pr < 8) {
        for (int df : {-1, 1}) {
            int pf = f + df;
            if (pf >= 0 && pf < 8) {
                const Piece& p = cells[pr][pf];
                if (p.color == byColor && p.type == PieceType::PAWN) return true;
            }
        }
    }

    // ── Knight attacks ───────────────────────────────────────────────────
    static const int knightDr[] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int knightDf[] = {-1, 1,-2, 2,-2, 2,-1, 1};
    for (int i = 0; i < 8; ++i) {
        int nr = r + knightDr[i], nf = f + knightDf[i];
        if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            const Piece& p = cells[nr][nf];
            if (p.color == byColor && p.type == PieceType::KNIGHT) return true;
        }
    }

    // ── Sliding pieces (bishop/rook/queen) ───────────────────────────────
    // Diagonal directions → bishop/queen
    static const int diagDr[] = {-1,-1, 1, 1};
    static const int diagDf[] = {-1, 1,-1, 1};
    for (int d = 0; d < 4; ++d) {
        int nr = r + diagDr[d], nf = f + diagDf[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            const Piece& p = cells[nr][nf];
            if (!p.isEmpty()) {
                if (p.color == byColor &&
                   (p.type == PieceType::BISHOP || p.type == PieceType::QUEEN))
                    return true;
                break;
            }
            nr += diagDr[d]; nf += diagDf[d];
        }
    }
    // Straight directions → rook/queen
    static const int lineDr[] = {-1, 1, 0, 0};
    static const int lineDf[] = { 0, 0,-1, 1};
    for (int d = 0; d < 4; ++d) {
        int nr = r + lineDr[d], nf = f + lineDf[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            const Piece& p = cells[nr][nf];
            if (!p.isEmpty()) {
                if (p.color == byColor &&
                   (p.type == PieceType::ROOK || p.type == PieceType::QUEEN))
                    return true;
                break;
            }
            nr += lineDr[d]; nf += lineDf[d];
        }
    }

    // ── King attacks ─────────────────────────────────────────────────────
    for (int dr = -1; dr <= 1; ++dr)
        for (int df = -1; df <= 1; ++df) {
            if (dr == 0 && df == 0) continue;
            int nr = r + dr, nf = f + df;
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                const Piece& p = cells[nr][nf];
                if (p.color == byColor && p.type == PieceType::KING) return true;
            }
        }

    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Apply / undo move
// ─────────────────────────────────────────────────────────────────────────────

Board::UndoInfo Board::applyMove(const Move& m) {
    UndoInfo ui;
    ui.enPassantPrev = enPassantSquare;
    ui.castlingPrev  = castlingRights;
    ui.halfMovePrev  = halfMoveClock;
    ui.wasCastleMove = false;
    ui.rookFrom = ui.rookTo = {-1,-1};
    ui.kingFrom = {-1,-1};

    Piece moving = at(m.from);
    Piece target = at(m.to);
    ui.captured       = target;
    ui.capturedSquare = m.to;

    // ── En passant capture ───────────────────────────────────────────────
    bool isEP = (moving.type == PieceType::PAWN && m.to == enPassantSquare);
    if (isEP) {
        int captureRank = m.from.rank;   // The captured pawn is on the same rank as the moving pawn
        ui.capturedSquare = makeSquare(captureRank, m.to.file);
        ui.captured       = at(ui.capturedSquare);
        removePiece(ui.capturedSquare);
    }

    // ── Castle move ──────────────────────────────────────────────────────
    bool isCastle = (moving.type == PieceType::KING &&
                     abs(m.to.file - m.from.file) == 2);
    if (isCastle) {
        ui.wasCastleMove = true;
        ui.kingFrom = m.from;
        bool kingside = (m.to.file == 6);
        int  rookFromFile = kingside ? 7 : 0;
        int  rookToFile   = kingside ? 5 : 3;
        int  r            = m.from.rank;
        ui.rookFrom = makeSquare(r, rookFromFile);
        ui.rookTo   = makeSquare(r, rookToFile);
        // Move rook
        Piece rook = at(ui.rookFrom);
        removePiece(ui.rookFrom);
        placePiece(ui.rookTo, rook);
    }

    // ── Reset en passant square ──────────────────────────────────────────
    enPassantSquare = {-1,-1};

    // ── Move piece ───────────────────────────────────────────────────────
    if (m.promotion != PieceType::NONE) {
        moving.type = m.promotion;
    }
    placePiece(m.to, moving);
    removePiece(m.from);

    // ── Update king cache ────────────────────────────────────────────────
    if (moving.type == PieceType::KING) {
        kingSquare(moving.color) = m.to;
    }

    // ── Set new en passant square ────────────────────────────────────────
    if (moving.type == PieceType::PAWN && abs(m.to.rank - m.from.rank) == 2) {
        enPassantSquare = makeSquare((m.from.rank + m.to.rank) / 2, m.from.file);
    }

    // ── Update castling rights ───────────────────────────────────────────
    auto stripCastle = [&](Square s) {
        if (s == makeSquare(0, 0)) castlingRights &= ~CASTLE_WQ;
        if (s == makeSquare(0, 7)) castlingRights &= ~CASTLE_WK;
        if (s == makeSquare(7, 0)) castlingRights &= ~CASTLE_BQ;
        if (s == makeSquare(7, 7)) castlingRights &= ~CASTLE_BK;
        if (s == makeSquare(0, 4)) castlingRights &= ~(CASTLE_WK | CASTLE_WQ);
        if (s == makeSquare(7, 4)) castlingRights &= ~(CASTLE_BK | CASTLE_BQ);
    };
    stripCastle(m.from);
    stripCastle(m.to);

    // ── Half-move clock ──────────────────────────────────────────────────
    if (moving.type == PieceType::PAWN || !target.isEmpty() || isEP)
        halfMoveClock = 0;
    else
        ++halfMoveClock;

    if (sideToMove == Color::BLACK) ++fullMoveNumber;
    sideToMove = opponent(sideToMove);

    return ui;
}

void Board::undoMove(const Move& m, const UndoInfo& ui) {
    sideToMove     = opponent(sideToMove);
    enPassantSquare = ui.enPassantPrev;
    castlingRights  = ui.castlingPrev;
    halfMoveClock   = ui.halfMovePrev;
    if (sideToMove == Color::BLACK) --fullMoveNumber;

    Piece moving = at(m.to);

    // Undo promotion
    if (m.promotion != PieceType::NONE) {
        moving.type = PieceType::PAWN;
    }

    // Move piece back
    placePiece(m.from, moving);
    removePiece(m.to);

    // Update king cache
    if (moving.type == PieceType::KING) {
        kingSquare(moving.color) = m.from;
    }

    // Restore captured piece
    if (!ui.captured.isEmpty()) {
        placePiece(ui.capturedSquare, ui.captured);
    }

    // Undo castle rook
    if (ui.wasCastleMove) {
        Piece rook = at(ui.rookTo);
        removePiece(ui.rookTo);
        placePiece(ui.rookFrom, rook);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Insufficient material check
// ─────────────────────────────────────────────────────────────────────────────

bool Board::hasInsufficientMaterial() const {
    int wMinor = 0, bMinor = 0;
    bool wPawnRookQueen = false, bPawnRookQueen = false;
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            const Piece& p = cells[r][f];
            if (p.isEmpty() || p.type == PieceType::KING) continue;
            if (p.color == Color::WHITE) {
                if (p.type == PieceType::PAWN || p.type == PieceType::ROOK || p.type == PieceType::QUEEN)
                    wPawnRookQueen = true;
                else ++wMinor;
            } else {
                if (p.type == PieceType::PAWN || p.type == PieceType::ROOK || p.type == PieceType::QUEEN)
                    bPawnRookQueen = true;
                else ++bMinor;
            }
        }
    if (wPawnRookQueen || bPawnRookQueen) return false;
    // K vs K, K+B vs K, K+N vs K
    return (wMinor + bMinor) <= 1;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Zobrist hash
// ─────────────────────────────────────────────────────────────────────────────

uint64_t Board::zobristHash() const {
    uint64_t h = 0;
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            const Piece& p = cells[r][f];
            if (!p.isEmpty()) {
                int ci = static_cast<int>(p.color) - 1;
                int ti = static_cast<int>(p.type);
                h ^= zobristPiece[ci][ti][r][f];
            }
        }
    if (sideToMove == Color::BLACK) h ^= zobristSide;
    h ^= zobristCastle[castlingRights & 0xF];
    if (enPassantSquare.isValid()) h ^= zobristEP[enPassantSquare.file];
    return h;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Debug print
// ─────────────────────────────────────────────────────────────────────────────

void Board::print() const {
    const char sym[] = ".PNBRQK";
    std::cout << "  a b c d e f g h\n";
    for (int r = 7; r >= 0; --r) {
        std::cout << (r+1) << ' ';
        for (int f = 0; f < 8; ++f) {
            const Piece& p = cells[r][f];
            char c = sym[static_cast<int>(p.type)];
            if (p.color == Color::BLACK) c = tolower(c);
            std::cout << c << ' ';
        }
        std::cout << (r+1) << '\n';
    }
    std::cout << "  a b c d e f g h\n";
    std::cout << (sideToMove == Color::WHITE ? "White" : "Black") << " to move\n";
}

#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include "Board.h"
#include "PieceRenderer.h"
#include "MatchLogger.h"
#include "MoveGenerator.h"
#include "Engine.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <thread>
#include <atomic>
#include <mutex>
#include <optional>

// ─────────────────────────────────────────────────────────────────────────────
//  Rendering constants
// ─────────────────────────────────────────────────────────────────────────────

static constexpr int BOARD_SIZE      = 640;    // pixels
static constexpr int SIDEBAR_W       = 280;
static constexpr int WINDOW_W        = BOARD_SIZE + SIDEBAR_W;
static constexpr int WINDOW_H        = BOARD_SIZE;
static constexpr int CELL_SIZE       = BOARD_SIZE / 8;   // 80 px
static constexpr int PIECE_PAD       = 8;
static constexpr int PROMOTION_BOX_H = 110;

// Colour palette
struct Palette {
    SDL_Color lightSquare   = {240, 217, 181, 255};
    SDL_Color darkSquare    = { 81, 130,  88, 255};
    SDL_Color selectedSq    = {246, 246, 105, 200};
    SDL_Color legalMoveDot  = { 65, 110, 230, 160};
    SDL_Color lastMoveFrom  = {205, 210,  47, 180};
    SDL_Color lastMoveTo    = {205, 210,  47, 180};
    SDL_Color checkSq       = {220,  50,  50, 200};
    SDL_Color sidebar       = { 30,  30,  42, 255};
    SDL_Color sidebarText   = {220, 220, 235, 255};
    SDL_Color promotionBg   = { 45,  45,  65, 230};
    SDL_Color buttonNormal  = { 70,  90, 160, 255};
    SDL_Color buttonHover   = { 90, 120, 200, 255};
    SDL_Color moveHistoryBg = { 22,  22,  34, 255};
};

// ─────────────────────────────────────────────────────────────────────────────
//  Promotion choice overlay
// ─────────────────────────────────────────────────────────────────────────────

struct PromotionOverlay {
    bool     active   = false;
    Color    color    = Color::WHITE;
    Square   from;
    Square   to;
    int      x = 0, y = 0;   // top-left pixel of overlay
    // Four choices: Queen, Rook, Bishop, Knight
    static constexpr PieceType choices[4] = { PieceType::QUEEN, PieceType::ROOK,
                                               PieceType::BISHOP, PieceType::KNIGHT };
};

// ─────────────────────────────────────────────────────────────────────────────
//  Game class — owns Board, Engine and all SDL resources
// ─────────────────────────────────────────────────────────────────────────────

class Game {
public:
    Game();
    ~Game();

    bool init();     // SDL, window, renderer, fonts, textures
    void run();      // main loop

private:
    // ── SDL resources ─────────────────────────────────────────────────────
    SDL_Window*   window   = nullptr;
    SDL_Renderer* renderer = nullptr;
    TTF_Font*     fontLg   = nullptr;   // large (piece symbols, titles)
    TTF_Font*     fontMd   = nullptr;   // medium UI
    TTF_Font*     fontSm   = nullptr;   // small move list

    // ── Game state ────────────────────────────────────────────────────────
    Board              board;
    Engine             engine{4};           // depth-4 search
    GameState          gameState = GameState::PLAYING;

    // Player is always White; engine is Black
    bool               playerTurn = true;

    // Selection & legal moves
    Square             selected   = {-1,-1};
    std::vector<Move>  legalMoves;       // legal moves from selected square
    std::vector<Move>  allLegal;         // all legal moves for side to move

    // Last move highlight
    std::optional<Move> lastMove;

    // Promotion overlay
    PromotionOverlay   promo;

    // Move history (algebraic notation)
    struct HistoryEntry { std::string white, black; };
    std::vector<HistoryEntry> history;
    std::string lastSAN;

    // Repetition detection
    std::unordered_map<uint64_t, int> positionCount;

    // Engine async
    std::thread       engineThread;
    std::atomic<bool> engineThinking{false};
    std::mutex        boardMutex;
    Move              engineMove;
    std::atomic<bool> engineMoveReady{false};

    // Palette
    Palette pal;

    // ── Match logging ─────────────────────────────────────────────────────
    MatchLogger matchLogger;
    std::string lastMatchFile;

    // ── Helper methods ────────────────────────────────────────────────────
    void handleEvents();
    void update();
    void render();

    void renderBoard();
    void renderPieces();
    void renderHighlights();
    void renderPromotion();
    void renderSidebar();
    void renderMoveHistory();
    void renderStatusBar();
    void renderButton(const std::string& text, int x, int y, int w, int h,
                     bool hover, SDL_Color base);

    void handleBoardClick(int px, int py);
    void handlePromotionClick(int px, int py);

    void selectSquare(Square sq);
    void tryMove(Square to, PieceType promo = PieceType::NONE);
    void startEngineMove();
    void applyEngineMove();
    void newGame();

    void computeAllLegal();
    void updateGameState();
    std::string toSAN(const Board& b, const Move& m, const std::vector<Move>& legal);

    // Pixel ↔ board coordinate
    Square pixelToSquare(int x, int y) const;
    SDL_Rect squareRect(Square s) const;

    // Result string helper
    std::string gameResultString() const;

    // Draw rounded rect utility
    void fillRoundedRect(int x, int y, int w, int h, int radius, SDL_Color col);
    void setColor(SDL_Color c) { SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a); }

    // Text rendering helpers
    void renderText(const std::string& text, int x, int y, SDL_Color col,
                   TTF_Font* font, bool centredX = false, int centreW = 0);
    SDL_Texture* textTexture(const std::string& text, SDL_Color col, TTF_Font* font,
                             int& w, int& h);

    bool running = true;
    bool newGameRequested = false;
    // Button hover tracking
    bool hoverNew   = false;
    bool hoverFlip  = false;

    // Board flip (view from Black or White side)
    bool flipped = false;
};

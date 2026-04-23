#include "Game.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <iostream>
#include <sstream>
#include <cmath>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
//  Constructor / Destructor
// ─────────────────────────────────────────────────────────────────────────────

Game::Game() {
    engineMove = nullMove();
}

Game::~Game() {
    if (engineThread.joinable()) engineThread.join();
    if (fontSm)   TTF_CloseFont(fontSm);
    if (fontMd)   TTF_CloseFont(fontMd);
    if (fontLg)   TTF_CloseFont(fontLg);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window)   SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
}

// ─────────────────────────────────────────────────────────────────────────────
//  SDL Initialisation
// ─────────────────────────────────────────────────────────────────────────────

bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << '\n';
        return false;
    }
    if (TTF_Init() != 0) {
        std::cerr << "TTF_Init error: " << TTF_GetError() << '\n';
        return false;
    }

    window = SDL_CreateWindow(
        "Chess Engine — Alpha-Beta AI",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H,
        SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << '\n';
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << '\n';
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    // Load fonts from system fonts; fall back to a nearby embedded path
    // We'll try a few common Windows font locations:
    static const char* fontPaths[] = {
        "assets/NotoSans-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        nullptr
    };
    for (int i = 0; fontPaths[i]; ++i) {
        fontLg = TTF_OpenFont(fontPaths[i], 54);
        if (fontLg) {
            fontMd = TTF_OpenFont(fontPaths[i], 20);
            fontSm = TTF_OpenFont(fontPaths[i], 15);
            break;
        }
    }
    if (!fontLg) {
        std::cerr << "Could not open any font: " << TTF_GetError() << '\n';
        return false;
    }

    matchLogger.startGame(engine.searchDepth);
    computeAllLegal();
    positionCount[board.zobristHash()]++;

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Main loop
// ─────────────────────────────────────────────────────────────────────────────

void Game::run() {
    while (running) {
        handleEvents();
        update();
        render();
        SDL_Delay(8);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Event handling
// ─────────────────────────────────────────────────────────────────────────────

void Game::handleEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) { running = false; return; }

        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
            running = false; return;
        }
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_n) {
            newGame(); return;
        }
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_f) {
            flipped = !flipped;
        }

        if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
            int mx = e.button.x, my = e.button.y;

            // Sidebar buttons
            // New Game button: x=BOARD_SIZE+20, y=WINDOW_H-100, w=240, h=40
            if (mx >= BOARD_SIZE + 20 && mx <= BOARD_SIZE + 260 &&
                my >= WINDOW_H - 110  && my <= WINDOW_H - 70) {
                newGame(); return;
            }
            // Flip button: x=BOARD_SIZE+20, y=WINDOW_H-60, w=240, h=40
            if (mx >= BOARD_SIZE + 20 && mx <= BOARD_SIZE + 260 &&
                my >= WINDOW_H - 60   && my <= WINDOW_H - 20) {
                flipped = !flipped; return;
            }

            if (promo.active) {
                handlePromotionClick(mx, my);
            } else if (mx < BOARD_SIZE) {
                handleBoardClick(mx, my);
            }
        }

        // Track mouse for hover effects
        if (e.type == SDL_MOUSEMOTION) {
            int mx = e.motion.x, my = e.motion.y;
            hoverNew  = (mx >= BOARD_SIZE+20 && mx <= BOARD_SIZE+260 &&
                         my >= WINDOW_H-110  && my <= WINDOW_H-70);
            hoverFlip = (mx >= BOARD_SIZE+20 && mx <= BOARD_SIZE+260 &&
                         my >= WINDOW_H-60   && my <= WINDOW_H-20);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Update (engine thread result collection)
// ─────────────────────────────────────────────────────────────────────────────

void Game::update() {
    if (engineMoveReady.load()) {
        engineMoveReady.store(false);
        applyEngineMove();
    }
    if (newGameRequested) {
        newGameRequested = false;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Coordinate helpers
// ─────────────────────────────────────────────────────────────────────────────

Square Game::pixelToSquare(int x, int y) const {
    if (x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE) return {-1,-1};
    int f = x / CELL_SIZE;
    int r = 7 - (y / CELL_SIZE);
    if (flipped) { f = 7 - f; r = 7 - r; }
    return makeSquare(r, f);
}

SDL_Rect Game::squareRect(Square s) const {
    int df = s.file;
    int dr = 7 - s.rank;
    if (flipped) { df = 7 - df; dr = 7 - dr; }
    return { df * CELL_SIZE, dr * CELL_SIZE, CELL_SIZE, CELL_SIZE };
}

// ─────────────────────────────────────────────────────────────────────────────
//  Board click
// ─────────────────────────────────────────────────────────────────────────────

void Game::handleBoardClick(int px, int py) {
    if (!playerTurn || gameState != GameState::PLAYING || engineThinking.load())
        return;

    Square sq = pixelToSquare(px, py);
    if (!sq.isValid()) return;

    if (selected.isValid()) {
        // Check if click is one of the legal destinations
        for (const Move& m : legalMoves) {
            if (m.to == sq) {
                // Pawn promotion?
                bool isPromo = (board.at(selected).type == PieceType::PAWN &&
                                (sq.rank == 7 || sq.rank == 0));
                if (isPromo && m.promotion == PieceType::NONE) {
                    // Show promotion overlay
                    promo.active = true;
                    promo.color  = board.sideToMove;
                    promo.from   = selected;
                    promo.to     = sq;
                    // Position overlay above/below target square
                    SDL_Rect r = squareRect(sq);
                    promo.x = r.x;
                    promo.y = (sq.rank == 7) ? r.y : r.y - PROMOTION_BOX_H + CELL_SIZE;
                    selected  = {-1,-1};
                    legalMoves.clear();
                    return;
                }
                if (isPromo) {
                    tryMove(sq, m.promotion);
                } else {
                    tryMove(sq);
                }
                return;
            }
        }
        // Not a legal move — try re-selecting
        const Piece& p = board.at(sq);
        if (!p.isEmpty() && p.color == board.sideToMove) {
            selectSquare(sq);
        } else {
            selected = {-1,-1};
            legalMoves.clear();
        }
    } else {
        const Piece& p = board.at(sq);
        if (!p.isEmpty() && p.color == board.sideToMove) {
            selectSquare(sq);
        }
    }
}

void Game::handlePromotionClick(int px, int py) {
    // Four pieces laid out horizontally: Q R B N
    for (int i = 0; i < 4; ++i) {
        int bx = promo.x + i * CELL_SIZE;
        int by = promo.y;
        if (px >= bx && px < bx + CELL_SIZE && py >= by && py < by + PROMOTION_BOX_H) {
            promo.active = false;
            tryMove(promo.to, PromotionOverlay::choices[i]);
            return;
        }
    }
    promo.active = false;
}

void Game::selectSquare(Square sq) {
    selected   = sq;
    legalMoves.clear();
    for (const Move& m : allLegal)
        if (m.from == sq) legalMoves.push_back(m);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Apply player move
// ─────────────────────────────────────────────────────────────────────────────

void Game::tryMove(Square to, PieceType promoType) {
    // Build move
    Move m = { selected, to, promoType };
    // Verify it's legal
    bool found = false;
    for (const Move& lm : allLegal)
        if (lm == m) { found = true; break; }
    if (!found) {
        // Try matching ignoring promo (will be set for promotion squares)
        for (const Move& lm : allLegal)
            if (lm.from == m.from && lm.to == m.to) { m = lm; found = true; break; }
    }
    if (!found) { selected = {-1,-1}; legalMoves.clear(); return; }

    lastSAN  = toSAN(board, m, allLegal);
    bool wasWhite = (board.sideToMove == Color::WHITE);
    board.applyMove(m);
    lastMove = m;
    positionCount[board.zobristHash()]++;
    matchLogger.recordMove(lastSAN, wasWhite);

    // Record history
    if (board.sideToMove == Color::BLACK) {
        history.push_back({ lastSAN, "" });
    } else {
        if (!history.empty()) history.back().black = lastSAN;
        else history.push_back({"", lastSAN});
    }

    selected   = {-1,-1};
    legalMoves.clear();
    computeAllLegal();
    updateGameState();

    if (gameState != GameState::PLAYING && gameState != GameState::CHECK) {
        lastMatchFile = matchLogger.finishGame(gameResultString());
    }
    if (gameState == GameState::PLAYING || gameState == GameState::CHECK) {
        playerTurn = false;
        startEngineMove();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Engine
// ─────────────────────────────────────────────────────────────────────────────

void Game::startEngineMove() {
    engineThinking.store(true);
    engineMoveReady.store(false);

    if (engineThread.joinable()) engineThread.join();
    engineThread = std::thread([this]() {
        Board copy = board;   // work on a copy
        Move m = engine.getBestMove(copy);
        {
            std::lock_guard<std::mutex> lk(boardMutex);
            engineMove = m;
        }
        engineMoveReady.store(true);
        engineThinking.store(false);
    });
}

void Game::applyEngineMove() {
    Move m;
    { std::lock_guard<std::mutex> lk(boardMutex); m = engineMove; }
    if (m.isNull()) { playerTurn = true; return; }

    lastSAN  = toSAN(board, m, allLegal);
    bool wasWhite = (board.sideToMove == Color::WHITE);
    board.applyMove(m);
    lastMove = m;
    positionCount[board.zobristHash()]++;
    matchLogger.recordMove(lastSAN, wasWhite);

    if (board.sideToMove == Color::BLACK) {
        history.push_back({ "...", lastSAN });
    } else {
        if (!history.empty()) history.back().black = lastSAN;
        else history.push_back({"", lastSAN});
    }

    computeAllLegal();
    updateGameState();
    if (gameState != GameState::PLAYING && gameState != GameState::CHECK) {
        lastMatchFile = matchLogger.finishGame(gameResultString());
    }
    playerTurn = true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  New game
// ─────────────────────────────────────────────────────────────────────────────

void Game::newGame() {
    if (engineThread.joinable()) {
        engineThinking.store(false);
        engineThread.join();
    }
    board.reset();
    selected   = {-1,-1};
    legalMoves.clear();
    lastMove   = std::nullopt;
    promo.active = false;
    history.clear();
    positionCount.clear();
    gameState  = GameState::PLAYING;
    playerTurn = true;
    engineMoveReady.store(false);
    lastMatchFile.clear();
    matchLogger.startGame(engine.searchDepth);
    computeAllLegal();
    positionCount[board.zobristHash()]++;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Game state helpers
// ─────────────────────────────────────────────────────────────────────────────

void Game::computeAllLegal() {
    allLegal = MoveGenerator::generateLegalMoves(board);
}

void Game::updateGameState() {
    if (board.halfMoveClock >= 100) { gameState = GameState::DRAW_50_MOVE; return; }
    if (board.hasInsufficientMaterial()) { gameState = GameState::DRAW_INSUFFICIENT; return; }
    uint64_t h = board.zobristHash();
    if (positionCount[h] >= 3) { gameState = GameState::DRAW_REPETITION; return; }

    if (allLegal.empty()) {
        if (board.isInCheck(board.sideToMove)) gameState = GameState::CHECKMATE;
        else                                    gameState = GameState::STALEMATE;
    } else {
        gameState = board.isInCheck(board.sideToMove) ? GameState::CHECK
                                                       : GameState::PLAYING;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  SAN (simplified – for display in move list)
// ─────────────────────────────────────────────────────────────────────────────

std::string Game::toSAN(const Board& b, const Move& m, const std::vector<Move>& legal) {
    const Piece& moving = b.at(m.from);
    bool isCapture = !b.at(m.to).isEmpty() ||
                     (moving.type == PieceType::PAWN && m.to == b.enPassantSquare);
    const char sym[] = "PNBRQK";

    std::string san;
    if (moving.type == PieceType::KING && abs(m.to.file - m.from.file) == 2) {
        san = (m.to.file == 6) ? "O-O" : "O-O-O";
    } else {
        if (moving.type != PieceType::PAWN) san += sym[static_cast<int>(moving.type) - 1];
        // Disambiguation
        if (moving.type != PieceType::PAWN) {
            for (const Move& lm : legal) {
                if (lm == m) continue;
                if (b.at(lm.from).type == moving.type && lm.to == m.to) {
                    if (lm.from.file != m.from.file)
                        san += static_cast<char>('a' + m.from.file);
                    else
                        san += static_cast<char>('1' + m.from.rank);
                    break;
                }
            }
        } else if (isCapture) {
            san += static_cast<char>('a' + m.from.file);
        }
        if (isCapture) san += 'x';
        san += static_cast<char>('a' + m.to.file);
        san += static_cast<char>('1' + m.to.rank);
        if (m.promotion != PieceType::NONE)
            san += std::string("=") + sym[static_cast<int>(m.promotion) - 1];
    }

    // Check/checkmate suffix (peek ahead)
    Board copy = b;
    copy.applyMove(m);
    if (copy.isInCheck(copy.sideToMove)) {
        if (!MoveGenerator::hasLegalMove(copy)) san += '#';
        else                                     san += '+';
    }
    return san;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Game result string
// ─────────────────────────────────────────────────────────────────────────────

std::string Game::gameResultString() const {
    switch (gameState) {
        case GameState::CHECKMATE:
            return std::string(board.sideToMove == Color::WHITE ? "Black" : "White")
                   + " wins by checkmate";
        case GameState::STALEMATE:       return "Draw by stalemate";
        case GameState::DRAW_50_MOVE:    return "Draw by 50-move rule";
        case GameState::DRAW_REPETITION: return "Draw by threefold repetition";
        case GameState::DRAW_INSUFFICIENT: return "Draw by insufficient material";
        default:                         return "Game in progress";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Rendering
// ─────────────────────────────────────────────────────────────────────────────

void Game::render() {
    setColor({18, 18, 28, 255});
    SDL_RenderClear(renderer);

    renderBoard();
    renderHighlights();
    renderPieces();
    if (promo.active) renderPromotion();
    renderSidebar();

    SDL_RenderPresent(renderer);
}

void Game::renderBoard() {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            SDL_Rect rect = squareRect(makeSquare(r, f));
            bool light = (r + f) % 2 == 0;
            setColor(light ? pal.lightSquare : pal.darkSquare);
            SDL_RenderFillRect(renderer, &rect);
        }

    // Rank and file labels
    for (int i = 0; i < 8; ++i) {
        int r = flipped ? i : (7 - i);
        int f = flipped ? (7 - i) : i;
        // Rank numbers along left edge
        SDL_Rect rRect = squareRect(makeSquare(r, 0));
        std::string rankStr = std::to_string(r + 1);
        SDL_Color lc = ((r + 0) % 2 == 0) ? pal.darkSquare : pal.lightSquare;
        renderText(rankStr, rRect.x + 3, rRect.y + 3, lc, fontSm);
        // File letters along bottom edge
        SDL_Rect fRect = squareRect(makeSquare(0, f));
        std::string fileStr = std::string(1, static_cast<char>('a' + f));
        SDL_Color fc = ((0 + f) % 2 == 0) ? pal.darkSquare : pal.lightSquare;
        renderText(fileStr, fRect.x + CELL_SIZE - 14, fRect.y + CELL_SIZE - 18, fc, fontSm);
    }
}

void Game::renderHighlights() {
    // Last move
    if (lastMove.has_value()) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_Rect r1 = squareRect(lastMove->from);
        SDL_Rect r2 = squareRect(lastMove->to);
        setColor(pal.lastMoveFrom);
        SDL_RenderFillRect(renderer, &r1);
        setColor(pal.lastMoveTo);
        SDL_RenderFillRect(renderer, &r2);
    }

    // Check highlight
    if (gameState == GameState::CHECK || gameState == GameState::CHECKMATE) {
        SDL_Rect kr = squareRect(board.kingSquare(board.sideToMove));
        setColor(pal.checkSq);
        SDL_RenderFillRect(renderer, &kr);
    }

    // Selected square
    if (selected.isValid()) {
        SDL_Rect sr = squareRect(selected);
        setColor(pal.selectedSq);
        SDL_RenderFillRect(renderer, &sr);

        // Legal move dots
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (const Move& m : legalMoves) {
            SDL_Rect tr = squareRect(m.to);
            bool isCapture = !board.at(m.to).isEmpty();
            if (isCapture) {
                // Ring highlight for captures
                setColor(pal.legalMoveDot);
                for (int t = 2; t <= 5; ++t) {
                    SDL_Rect ring = { tr.x + t, tr.y + t, tr.w - 2*t, tr.h - 2*t };
                    SDL_RenderDrawRect(renderer, &ring);
                }
            } else {
                // Dot
                int cx = tr.x + CELL_SIZE / 2;
                int cy = tr.y + CELL_SIZE / 2;
                int rad = CELL_SIZE / 6;
                setColor(pal.legalMoveDot);
                for (int dy = -rad; dy <= rad; ++dy)
                    for (int dx = -rad; dx <= rad; ++dx)
                        if (dx*dx + dy*dy <= rad*rad)
                            SDL_RenderDrawPoint(renderer, cx + dx, cy + dy);
            }
        }
    }
}

void Game::renderPieces() {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            Square sq = makeSquare(r, f);
            const Piece& p = board.at(sq);
            if (p.isEmpty()) continue;
            SDL_Rect dest = squareRect(sq);
            // Dim selected piece slightly so the yellow highlight shows through
            if (sq == selected) {
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            }
            PieceRenderer::draw(renderer, dest, p.type, p.color);
        }
}

void Game::renderPromotion() {
    int ox = promo.x;
    int oy = promo.y;
    int bw = CELL_SIZE * 4;

    // Background panel
    SDL_Rect bg = { ox - 4, oy - 4, bw + 8, PROMOTION_BOX_H + 8 };
    setColor({ 20, 20, 35, 240 });
    SDL_RenderFillRect(renderer, &bg);
    setColor({100, 100, 180, 255});
    SDL_RenderDrawRect(renderer, &bg);

    // Four piece choices drawn with PieceRenderer
    for (int i = 0; i < 4; ++i) {
        SDL_Rect cell = { ox + i * CELL_SIZE, oy, CELL_SIZE, PROMOTION_BOX_H };
        bool light = (i % 2 == 0);
        setColor(light ? SDL_Color{180,160,130,255} : SDL_Color{90,110,60,255});
        SDL_RenderFillRect(renderer, &cell);
        PieceRenderer::draw(renderer, cell, PromotionOverlay::choices[i], promo.color);

        // Label
        const char* labels[] = {"Q","R","B","N"};
        renderText(labels[i], cell.x + cell.w/2 - 5,
                   cell.y + PROMOTION_BOX_H - 18,
                   {220,220,240,255}, fontSm);
    }
}

void Game::renderSidebar() {
    // Background
    SDL_Rect sidebar = { BOARD_SIZE, 0, SIDEBAR_W, WINDOW_H };
    setColor(pal.sidebar);
    SDL_RenderFillRect(renderer, &sidebar);

    // Divider
    setColor({60, 60, 90, 255});
    SDL_RenderDrawLine(renderer, BOARD_SIZE, 0, BOARD_SIZE, WINDOW_H);

    // Title
    renderText("Chess Engine", BOARD_SIZE + 20, 18, {200, 210, 255, 255}, fontMd);
    renderText("Alpha-Beta AI", BOARD_SIZE + 20, 42, {120, 140, 200, 255}, fontSm);

    // Horizontal rule
    setColor({60, 60, 90, 255});
    SDL_RenderDrawLine(renderer, BOARD_SIZE+10, 68, WINDOW_W-10, 68);

    // Status
    std::string statusText;
    SDL_Color statusCol = pal.sidebarText;
    switch (gameState) {
        case GameState::PLAYING:
            statusText = engineThinking.load() ? "Engine thinking..." :
                         (playerTurn ? "Your turn (White)" : "Engine's turn");
            statusCol = engineThinking.load() ? SDL_Color{255,200,50,255}
                                               : SDL_Color{100,220,130,255};
            break;
        case GameState::CHECK:
            statusText = std::string(board.sideToMove == Color::WHITE ? "White" : "Black") + " is in CHECK!";
            statusCol = {255, 100, 80, 255};
            break;
        case GameState::CHECKMATE:
            statusText = std::string(board.sideToMove == Color::WHITE ? "Black" : "White") + " wins!";
            statusCol = {255, 80, 80, 255};
            break;
        case GameState::STALEMATE:      statusText = "Stalemate — Draw!"; statusCol = {200,200,100,255}; break;
        case GameState::DRAW_50_MOVE:   statusText = "Draw (50-move rule)"; statusCol = {200,200,100,255}; break;
        case GameState::DRAW_REPETITION:statusText = "Draw (repetition)"; statusCol = {200,200,100,255}; break;
        case GameState::DRAW_INSUFFICIENT:statusText = "Draw (insuf. material)"; statusCol = {200,200,100,255}; break;
    }
    renderText(statusText, BOARD_SIZE + 20, 78, statusCol, fontSm);

    // Engine info
    std::string depthStr = "Search depth: " + std::to_string(engine.searchDepth);
    std::string nodesStr = "Nodes: " + std::to_string(engine.nodesSearched);
    renderText(depthStr, BOARD_SIZE + 20, 103, {150,155,185,255}, fontSm);
    renderText(nodesStr, BOARD_SIZE + 20, 122, {150,155,185,255}, fontSm);

    // Separator
    setColor({60, 60, 90, 255});
    SDL_RenderDrawLine(renderer, BOARD_SIZE+10, 143, WINDOW_W-10, 143);

    // Move history label
    renderText("Move History", BOARD_SIZE + 20, 150, {180,190,220,255}, fontSm);

    if (!lastMatchFile.empty()) {
        std::string name = lastMatchFile;
        // Strip "matches/" prefix if present to fit
        if (name.find("matches/") == 0) name = name.substr(8);
        renderText("Saved: " + name, BOARD_SIZE + 20, 168, {100,200,100,255}, fontSm);
    }

    // Move history list
    renderMoveHistory();

    // Buttons
    renderButton("New Game (N)", BOARD_SIZE+20, WINDOW_H-110, 240, 40,
                 hoverNew, pal.buttonNormal);
    renderButton("Flip Board (F)", BOARD_SIZE+20, WINDOW_H-60, 240, 40,
                 hoverFlip, {60,90,80,255});

    // Hint
    renderText("ESC to quit", BOARD_SIZE + 80, WINDOW_H - 14,
               {80,80,110,255}, fontSm);
}

void Game::renderMoveHistory() {
    int startY = 190;
    int lineH  = 18;
    int maxRows = (WINDOW_H - 180) / lineH - 5;
    int startIdx = std::max(0, static_cast<int>(history.size()) - maxRows);

    for (int i = startIdx; i < static_cast<int>(history.size()); ++i) {
        const auto& entry = history[i];
        int y = startY + (i - startIdx) * lineH;

        // Move number
        std::string num = std::to_string(i + 1) + ".";
        renderText(num, BOARD_SIZE + 15, y, {100,110,150,255}, fontSm);

        // White move
        renderText(entry.white, BOARD_SIZE + 45,  y, {220,220,240,255}, fontSm);
        // Black move
        renderText(entry.black, BOARD_SIZE + 155, y, {180,190,210,255}, fontSm);
    }
}

void Game::renderButton(const std::string& text, int x, int y, int w, int h,
                        bool hover, SDL_Color base) {
    SDL_Color col = hover ? SDL_Color{(uint8_t)std::min(255,base.r+30),
                                      (uint8_t)std::min(255,base.g+30),
                                      (uint8_t)std::min(255,base.b+30), 255}
                          : base;
    setColor(col);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderFillRect(renderer, &r);
    setColor({255,255,255,255});
    SDL_RenderDrawRect(renderer, &r);
    int tw, th;
    SDL_Texture* tex = textTexture(text, {240,240,255,255}, fontSm, tw, th);
    if (tex) {
        SDL_Rect dst = { x + (w-tw)/2, y + (h-th)/2, tw, th };
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Text rendering helpers
// ─────────────────────────────────────────────────────────────────────────────

SDL_Texture* Game::textTexture(const std::string& text, SDL_Color col,
                               TTF_Font* font, int& w, int& h) {
    if (text.empty()) return nullptr;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), col);
    if (!surf) return nullptr;
    w = surf->w; h = surf->h;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

void Game::renderText(const std::string& text, int x, int y, SDL_Color col,
                      TTF_Font* font, bool centredX, int centreW) {
    int w, h;
    SDL_Texture* tex = textTexture(text, col, font, w, h);
    if (!tex) return;
    int dx = centredX ? (x + (centreW - w) / 2) : x;
    SDL_Rect dst = { dx, y, w, h };
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
}

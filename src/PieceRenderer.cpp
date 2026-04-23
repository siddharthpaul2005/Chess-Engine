#include "PieceRenderer.h"
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
//  Colour palette
// ─────────────────────────────────────────────────────────────────────────────

static constexpr SDL_Color WHITE_FILL   = {240, 232, 200, 255};
static constexpr SDL_Color WHITE_BORDER = { 40,  35,  25, 255};
static constexpr SDL_Color BLACK_FILL   = { 40,  38,  32, 255};
static constexpr SDL_Color BLACK_BORDER = {210, 200, 170, 255};

// ─────────────────────────────────────────────────────────────────────────────
//  Low-level drawing helpers
// ─────────────────────────────────────────────────────────────────────────────

void PieceRenderer::fillCircle(SDL_Renderer* r, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = static_cast<int>(std::sqrt(radius * radius - dy * dy));
        SDL_RenderDrawLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void PieceRenderer::drawCircle(SDL_Renderer* r, int cx, int cy, int radius) {
    int x = 0, y = radius;
    int d = 3 - 2 * radius;
    while (y >= x) {
        SDL_RenderDrawPoint(r, cx + x, cy + y);
        SDL_RenderDrawPoint(r, cx - x, cy + y);
        SDL_RenderDrawPoint(r, cx + x, cy - y);
        SDL_RenderDrawPoint(r, cx - x, cy - y);
        SDL_RenderDrawPoint(r, cx + y, cy + x);
        SDL_RenderDrawPoint(r, cx - y, cy + x);
        SDL_RenderDrawPoint(r, cx + y, cy - x);
        SDL_RenderDrawPoint(r, cx - y, cy - x);
        if (d < 0) d += 4 * x + 6;
        else      { d += 4 * (x - y) + 10; --y; }
        ++x;
    }
}

void PieceRenderer::fillRect(SDL_Renderer* r, int x, int y, int w, int h) {
    SDL_Rect rect = {x, y, w, h};
    SDL_RenderFillRect(r, &rect);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Piece drawing routines
//  All coordinates derived from sq.x/sq.y/sq.w/sq.h so they scale correctly.
// ─────────────────────────────────────────────────────────────────────────────

// Helper: draw a thick outline circle
static void thickCircle(SDL_Renderer* r, int cx, int cy, int rad, int thick) {
    for (int t = 0; t < thick; ++t) {
        int x = 0, y = rad - t;
        int d = 3 - 2 * (rad - t);
        while (y >= x) {
            SDL_RenderDrawPoint(r, cx + x, cy + y);
            SDL_RenderDrawPoint(r, cx - x, cy + y);
            SDL_RenderDrawPoint(r, cx + x, cy - y);
            SDL_RenderDrawPoint(r, cx - x, cy - y);
            SDL_RenderDrawPoint(r, cx + y, cy + x);
            SDL_RenderDrawPoint(r, cx - y, cy + x);
            SDL_RenderDrawPoint(r, cx + y, cy - x);
            SDL_RenderDrawPoint(r, cx - y, cy - x);
            if (d < 0) d += 4 * x + 6;
            else { d += 4 * (x - (rad - t)) + 10; --y; }
            ++x;
        }
    }
}

// ── PAWN ─────────────────────────────────────────────────────────────────────
void PieceRenderer::drawPawn(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base platform
    int baseY  = y + h - h / 7;
    int baseH  = h / 7;
    int baseW  = w * 6 / 10;
    setColor(r, fill);
    fillRect(r, cx - baseW / 2, baseY, baseW, baseH);
    setColor(r, border);
    SDL_Rect baseRect = {cx - baseW / 2, baseY, baseW, baseH};
    SDL_RenderDrawRect(r, &baseRect);

    // Stem
    int stemW = w / 5;
    int stemY = y + h * 5 / 9;
    int stemH = h * 2 / 9;
    setColor(r, fill);
    fillRect(r, cx - stemW / 2, stemY, stemW, stemH);
    setColor(r, border);
    SDL_RenderDrawLine(r, cx - stemW / 2, stemY, cx - stemW / 2, stemY + stemH);
    SDL_RenderDrawLine(r, cx + stemW / 2, stemY, cx + stemW / 2, stemY + stemH);

    // Head (circle)
    int headRad = w / 6;
    int headCY  = y + h * 4 / 9;
    setColor(r, fill);
    fillCircle(r, cx, headCY, headRad);
    setColor(r, border);
    thickCircle(r, cx, headCY, headRad, 2);
}

// ── KNIGHT ────────────────────────────────────────────────────────────────────
void PieceRenderer::drawKnight(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base
    int baseW = w * 6 / 10, baseH = h / 7;
    int baseY = y + h - baseH;
    setColor(r, fill);
    fillRect(r, cx - baseW / 2, baseY, baseW, baseH);
    setColor(r, border);
    SDL_Rect br = {cx - baseW / 2, baseY, baseW, baseH};
    SDL_RenderDrawRect(r, &br);

    // Neck/body (trapezoid approximated with rect)
    int bodyW  = w * 5 / 12;
    int bodyH  = h * 3 / 10;
    int bodyY  = baseY - bodyH;
    int bodyX  = cx - bodyW / 2 + w / 12;  // slightly right-shifted (horse faces right)
    setColor(r, fill);
    fillRect(r, bodyX, bodyY, bodyW, bodyH);

    // Head (wider rectangle, slightly offset)
    int headW = w * 5 / 10;
    int headH = h * 3 / 10;
    int headX = cx - headW / 2 + w / 8;
    int headY = bodyY - headH + h / 14;
    setColor(r, fill);
    fillRect(r, headX, headY, headW, headH);

    // Snout extending left
    int snoutW = w / 5, snoutH = h / 8;
    int snoutX = headX - snoutW + w / 20;
    int snoutY = headY + headH - snoutH - h / 14;
    setColor(r, fill);
    fillRect(r, snoutX, snoutY, snoutW, snoutH);

    // Ear (small triangle approximated as rectangle)
    int earW = w / 8, earH = h / 8;
    setColor(r, fill);
    fillRect(r, headX + headW - earW - w / 16, headY - earH / 2, earW, earH);

    // Outline
    setColor(r, border);
    SDL_RenderDrawLine(r, bodyX,          bodyY,          bodyX + bodyW, bodyY);
    SDL_RenderDrawLine(r, bodyX,          bodyY,          bodyX,         baseY);
    SDL_RenderDrawLine(r, bodyX + bodyW,  bodyY,          bodyX + bodyW, baseY);
    SDL_RenderDrawLine(r, headX,          headY,          headX + headW, headY);
    SDL_RenderDrawLine(r, headX,          headY,          headX,         bodyY);
    SDL_RenderDrawLine(r, headX + headW,  headY,          headX + headW, headY + headH);
    SDL_RenderDrawLine(r, headX,          headY + headH,  snoutX,        headY + headH);
    SDL_RenderDrawLine(r, snoutX,         snoutY,         snoutX + snoutW, snoutY);
    SDL_RenderDrawLine(r, snoutX,         snoutY,         snoutX,        snoutY + snoutH);
    SDL_RenderDrawLine(r, snoutX,         snoutY + snoutH, headX,        snoutY + snoutH);

    // Eye dot
    setColor(r, border);
    int eyeX = headX + headW * 2 / 5;
    int eyeY = headY + headH / 3;
    SDL_RenderDrawLine(r, eyeX - 1, eyeY, eyeX + 1, eyeY);
    SDL_RenderDrawLine(r, eyeX, eyeY - 1, eyeX, eyeY + 1);
}

// ── BISHOP ────────────────────────────────────────────────────────────────────
void PieceRenderer::drawBishop(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base
    int baseW = w * 6 / 10, baseH = h / 7;
    setColor(r, fill);
    fillRect(r, cx - baseW / 2, y + h - baseH, baseW, baseH);
    setColor(r, border);
    SDL_Rect br = {cx - baseW / 2, y + h - baseH, baseW, baseH};
    SDL_RenderDrawRect(r, &br);

    // Body – tall diamond/kite shape using lines
    int bodyTopY  = y + h * 2 / 8;
    int bodyBotY  = y + h - baseH;
    int bodyHalfW = w * 3 / 10;
    int bodyMidY  = (bodyTopY + bodyBotY) / 2 + h / 8;

    setColor(r, fill);
    // Fill as a series of horizontal lines approximating the kite
    for (int py = bodyTopY; py <= bodyBotY; ++py) {
        float t = static_cast<float>(py - bodyTopY) / (bodyBotY - bodyTopY);
        int hw = (t < 0.4f)
                 ? static_cast<int>(bodyHalfW * (t / 0.4f))
                 : static_cast<int>(bodyHalfW * (1.0f - (t - 0.4f) / 0.6f));
        if (hw < 2) hw = 2;
        SDL_RenderDrawLine(r, cx - hw, py, cx + hw, py);
    }
    // Outline
    setColor(r, border);
    SDL_RenderDrawLine(r, cx,              bodyTopY, cx + bodyHalfW, bodyMidY);
    SDL_RenderDrawLine(r, cx + bodyHalfW,  bodyMidY, cx,             bodyBotY);
    SDL_RenderDrawLine(r, cx,              bodyTopY, cx - bodyHalfW, bodyMidY);
    SDL_RenderDrawLine(r, cx - bodyHalfW,  bodyMidY, cx,             bodyBotY);

    // Head ball
    int headRad = w / 7;
    setColor(r, fill);
    fillCircle(r, cx, bodyTopY, headRad);
    setColor(r, border);
    thickCircle(r, cx, bodyTopY, headRad, 2);

    // Tip dot
    setColor(r, border);
    fillCircle(r, cx, bodyTopY - headRad, 2);
}

// ── ROOK ──────────────────────────────────────────────────────────────────────
void PieceRenderer::drawRook(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base
    int baseW = w * 7 / 10, baseH = h / 8;
    int baseX = cx - baseW / 2;
    int baseY = y + h - baseH;
    setColor(r, fill);
    fillRect(r, baseX, baseY, baseW, baseH);
    setColor(r, border);
    SDL_Rect br = {baseX, baseY, baseW, baseH};
    SDL_RenderDrawRect(r, &br);

    // Shaft
    int shaftW = w * 5 / 10, shaftH = h * 4 / 9;
    int shaftX = cx - shaftW / 2;
    int shaftY = baseY - shaftH;
    setColor(r, fill);
    fillRect(r, shaftX, shaftY, shaftW, shaftH);
    setColor(r, border);
    SDL_RenderDrawLine(r, shaftX,          shaftY, shaftX,          shaftY + shaftH);
    SDL_RenderDrawLine(r, shaftX + shaftW, shaftY, shaftX + shaftW, shaftY + shaftH);

    // Battlements — three merlons at the top
    int topW    = w * 7 / 10;
    int topX    = cx - topW / 2;
    int topY    = shaftY - h / 7;
    int topH    = h / 7;
    int mW      = topW / 5;   // each merlon width
    int gapW    = topW / 5;   // gap width (2 gaps between 3 merlons)

    setColor(r, fill);
    fillRect(r, topX, topY, topW, topH);  // full band
    // Carve out two gaps (cut-outs)
    // Actually draw 3 merlons + flat fill below them up to shaft
    // Merlon positions: left, center, right
    int mYtop = topY;
    for (int i = 0; i < 3; ++i) {
        int mx = topX + i * (mW + gapW);
        setColor(r, fill);
        fillRect(r, mx, mYtop, mW, topH);
        setColor(r, border);
        SDL_Rect mr = {mx, mYtop, mW, topH};
        SDL_RenderDrawRect(r, &mr);
    }
    // Horizontal bar connecting merlons at their base
    setColor(r, fill);
    fillRect(r, topX, topY + topH, topW, h / 20);
    setColor(r, border);
    SDL_RenderDrawLine(r, topX, topY + topH, topX + topW, topY + topH);
    SDL_RenderDrawLine(r, topX, mYtop,       topX,        topY + topH + h / 20);
    SDL_RenderDrawLine(r, topX + topW, mYtop, topX + topW, topY + topH + h / 20);
}

// ── QUEEN ─────────────────────────────────────────────────────────────────────
void PieceRenderer::drawQueen(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base
    int baseW = w * 7 / 10, baseH = h / 8;
    setColor(r, fill);
    fillRect(r, cx - baseW / 2, y + h - baseH, baseW, baseH);
    setColor(r, border);
    SDL_Rect br = {cx - baseW / 2, y + h - baseH, baseW, baseH};
    SDL_RenderDrawRect(r, &br);

    // Body – slightly flared trapezoid
    int btmW = w * 6 / 10, topW2 = w * 4 / 10;
    int bodyBot = y + h - baseH;
    int bodyTop = y + h * 4 / 10;
    setColor(r, fill);
    for (int py = bodyTop; py <= bodyBot; ++py) {
        float t = static_cast<float>(py - bodyTop) / (bodyBot - bodyTop);
        int hw = static_cast<int>((topW2 / 2) + t * (btmW / 2 - topW2 / 2));
        SDL_RenderDrawLine(r, cx - hw, py, cx + hw, py);
    }
    setColor(r, border);
    SDL_RenderDrawLine(r, cx - btmW / 2, bodyBot, cx - topW2 / 2, bodyTop);
    SDL_RenderDrawLine(r, cx + btmW / 2, bodyBot, cx + topW2 / 2, bodyTop);

    // Crown – 5 small balls along the top of the body
    int ballRad = w / 12;
    int crownY  = bodyTop;
    int positions[] = {cx - topW2 / 2, cx - topW2 / 4, cx, cx + topW2 / 4, cx + topW2 / 2};
    int crownDip[]  = {0, ballRad, 0, ballRad, 0};  // alternating heights

    for (int i = 0; i < 5; ++i) {
        int bcy = crownY - crownDip[i];
        setColor(r, fill);
        fillCircle(r, positions[i], bcy, ballRad);
        setColor(r, border);
        thickCircle(r, positions[i], bcy, ballRad, 1);
    }

    // Crown connecting line
    setColor(r, border);
    SDL_RenderDrawLine(r, cx - topW2 / 2, crownY, cx + topW2 / 2, crownY);
}

// ── KING ──────────────────────────────────────────────────────────────────────
void PieceRenderer::drawKing(SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border) {
    int x = sq.x, y = sq.y, w = sq.w, h = sq.h;
    int cx = x + w / 2;

    // Base
    int baseW = w * 7 / 10, baseH = h / 8;
    setColor(r, fill);
    fillRect(r, cx - baseW / 2, y + h - baseH, baseW, baseH);
    setColor(r, border);
    SDL_Rect br = {cx - baseW / 2, y + h - baseH, baseW, baseH};
    SDL_RenderDrawRect(r, &br);

    // Body (similar to queen but shorter)
    int btmW = w * 6 / 10, topW2 = w * 4 / 10;
    int bodyBot = y + h - baseH;
    int bodyTop = y + h * 38 / 100;
    setColor(r, fill);
    for (int py = bodyTop; py <= bodyBot; ++py) {
        float t = static_cast<float>(py - bodyTop) / (bodyBot - bodyTop);
        int hw = static_cast<int>((topW2 / 2) + t * (btmW / 2 - topW2 / 2));
        SDL_RenderDrawLine(r, cx - hw, py, cx + hw, py);
    }
    setColor(r, border);
    SDL_RenderDrawLine(r, cx - btmW / 2, bodyBot, cx - topW2 / 2, bodyTop);
    SDL_RenderDrawLine(r, cx + btmW / 2, bodyBot, cx + topW2 / 2, bodyTop);
    SDL_RenderDrawLine(r, cx - topW2 / 2, bodyTop, cx + topW2 / 2, bodyTop);

    // Cross on top
    int crossCY  = bodyTop - h / 10;
    int crossHH  = h / 6;  // half-height of vertical bar
    int crossHW  = w / 7;  // half-width of horizontal bar
    int barThick = w / 10;
    // Vertical bar
    setColor(r, fill);
    fillRect(r, cx - barThick / 2, crossCY - crossHH, barThick, crossHH * 2);
    // Horizontal bar
    fillRect(r, cx - crossHW, crossCY - barThick / 2, crossHW * 2, barThick);
    // Outline cross
    setColor(r, border);
    SDL_Rect crossRect = {cx - barThick / 2, crossCY - crossHH, barThick, crossHH * 2};
    SDL_RenderDrawRect(r, &crossRect);
    SDL_RenderDrawLine(r, cx - crossHW, crossCY - barThick / 2, cx - barThick / 2, crossCY - barThick / 2);
    SDL_RenderDrawLine(r, cx - crossHW, crossCY + barThick / 2, cx - barThick / 2, crossCY + barThick / 2);
    SDL_RenderDrawLine(r, cx + crossHW, crossCY - barThick / 2, cx + barThick / 2, crossCY - barThick / 2);
    SDL_RenderDrawLine(r, cx + crossHW, crossCY + barThick / 2, cx + barThick / 2, crossCY + barThick / 2);
    SDL_RenderDrawLine(r, cx - crossHW, crossCY - barThick / 2, cx - crossHW, crossCY + barThick / 2);
    SDL_RenderDrawLine(r, cx + crossHW, crossCY - barThick / 2, cx + crossHW, crossCY + barThick / 2);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Public entry point
// ─────────────────────────────────────────────────────────────────────────────

void PieceRenderer::draw(SDL_Renderer* r, SDL_Rect sq, PieceType t, Color c) {
    SDL_Color fill   = (c == Color::WHITE) ? WHITE_FILL   : BLACK_FILL;
    SDL_Color border = (c == Color::WHITE) ? WHITE_BORDER : BLACK_BORDER;

    // Add a small inset padding so pieces don't touch the square edge
    int pad = sq.w / 10;
    sq.x += pad; sq.y += pad; sq.w -= 2 * pad; sq.h -= 2 * pad;

    switch (t) {
        case PieceType::PAWN:   drawPawn  (r, sq, fill, border); break;
        case PieceType::KNIGHT: drawKnight(r, sq, fill, border); break;
        case PieceType::BISHOP: drawBishop(r, sq, fill, border); break;
        case PieceType::ROOK:   drawRook  (r, sq, fill, border); break;
        case PieceType::QUEEN:  drawQueen (r, sq, fill, border); break;
        case PieceType::KING:   drawKing  (r, sq, fill, border); break;
        default: break;
    }
}

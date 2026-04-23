#pragma once
#include <SDL.h>
#include "Types.h"

// ─────────────────────────────────────────────────────────────────────────────
//  PieceRenderer — draws chess pieces as SDL2 primitives.
//  Each piece is drawn inside the given SDL_Rect (the square's pixel bounds).
//  White pieces use a light ivory fill with a dark border.
//  Black pieces use a dark fill with a light border.
// ─────────────────────────────────────────────────────────────────────────────

class PieceRenderer {
public:
    static void draw(SDL_Renderer* r, SDL_Rect sq, PieceType t, Color c);

private:
    // Low-level SDL2 drawing helpers
    static void fillCircle(SDL_Renderer* r, int cx, int cy, int radius);
    static void drawCircle(SDL_Renderer* r, int cx, int cy, int radius);
    static void fillRect(SDL_Renderer* r, int x, int y, int w, int h);

    // Individual piece drawing routines (coords normalised to sq)
    static void drawPawn   (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);
    static void drawKnight (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);
    static void drawBishop (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);
    static void drawRook   (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);
    static void drawQueen  (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);
    static void drawKing   (SDL_Renderer* r, SDL_Rect sq, SDL_Color fill, SDL_Color border);

    static void setColor(SDL_Renderer* r, SDL_Color c) {
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    }
};

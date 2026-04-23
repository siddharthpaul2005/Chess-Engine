#include "Game.h"
#include <iostream>

int main(int /*argc*/, char* /*argv*/[]) {
    Game game;
    if (!game.init()) {
        std::cerr << "Failed to initialise chess engine!\n";
        return 1;
    }
    game.run();
    return 0;
}

#include "ManualGame.h"

namespace {
    constexpr int kMaxRandomizeAttempts = 1000;      // shuffles to try before giving up
}

ManualGame::ManualGame(unsigned seed) : rng_(seed) { newGame(); }

bool ManualGame::randomize() {
    if (isGameOver()) return false;
    const std::string before = board().snapshot();
    for (int attempt = 0; attempt < kMaxRandomizeAttempts; ++attempt) {
        board().randomize(rng_);
        if (board().hasAnyMove()) {                  // never leave the player in a dead position
            finishLayoutChange();
            return true;
        }
    }
    board().restore(before);                         // no playable layout found: leave the board alone
    return false;
}
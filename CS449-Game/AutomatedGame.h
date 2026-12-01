#pragma once
#include <random>
#include "SolitaireGame.h"

// A game where the program chooses every move: a random legal jump each time.
class AutomatedGame : public SolitaireGame {
public:
    explicit AutomatedGame(unsigned seed = std::random_device{}());
    GameMode mode() const override { return GameMode::Automated; }

    bool autoMove();    // makes one random legal jump; false if the game is over or no jump exists
    int playToEnd();    // keeps calling autoMove() until it stops; returns how many jumps were made

private:
    std::mt19937 rng_;
};
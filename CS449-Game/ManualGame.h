#pragma once
#include <random>
#include "SolitaireGame.h"

// A game where a person chooses every move (clicks on the board) and may randomize the board.
class ManualGame : public SolitaireGame {
public:
    explicit ManualGame(unsigned seed = std::random_device{}());
    GameMode mode() const override { return GameMode::Manual; }

    bool randomize();   // reshuffles the pegs; false if the game is over or no playable layout was found

private:
    std::mt19937 rng_;
};
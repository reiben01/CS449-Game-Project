#include "GameFactory.h"
#include "AutomatedGame.h"
#include "ManualGame.h"

std::unique_ptr<SolitaireGame> createGame(GameMode mode) {
    if (mode == GameMode::Automated) return std::make_unique<AutomatedGame>();
    return std::make_unique<ManualGame>();
}
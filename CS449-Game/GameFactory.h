#pragma once
#include <memory>
#include "GameMode.h"
#include "SolitaireGame.h"
std::unique_ptr<SolitaireGame> createGame(GameMode mode);
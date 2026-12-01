#include "AutomatedGame.h"

AutomatedGame::AutomatedGame(unsigned seed) : rng_(seed) { newGame(); }

bool AutomatedGame::autoMove() {
    if (isGameOver()) return false;
    std::vector<Move> moves = board().allValidMoves();
    if (moves.empty()) return false;
    std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
    const Move& m = moves[pick(rng_)];
    return makeMove(m.fr, m.fc, m.tr, m.tc);          // same rules and recording as a manual move
}

int AutomatedGame::playToEnd() {
    int made = 0;
    while (autoMove()) ++made;
    return made;
}
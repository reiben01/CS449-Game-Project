#include "Replayer.h"
#include <stdexcept>
#include <utility>
#include <string>
#include "GameFactory.h"

Replayer::Replayer(GameRecord record) : record_(std::move(record)) {
    startFresh();
    while (hasNext()) step();               // dry run: throws now if any event is illegal
    reset();
}

void Replayer::startFresh() {
    game_ = createGame(record_.mode);
    game_->setBoardType(record_.type);
    game_->setBoardSize(record_.size);      // throws std::invalid_argument for a bad size
    game_->newGame();
    next_ = 0;
}

void Replayer::reset() { startFresh(); }

bool Replayer::step() {
    if (!hasNext()) return false;
    apply(record_.events[next_], next_);
    ++next_;
    return true;
}

void Replayer::apply(const GameEvent& e, std::size_t index) {
    const std::string where = "Event " + std::to_string(index + 1) + ": ";
    if (e.kind == GameEvent::Kind::Jump) {
        if (!game_->makeMove(e.move.fr, e.move.fc, e.move.tr, e.move.tc))
            throw std::invalid_argument(where + "illegal move.");
    }
    else {
        try { game_->applyRecordedLayout(e.layout); }
        catch (const std::invalid_argument& ex) { throw std::invalid_argument(where + ex.what()); }
    }
}
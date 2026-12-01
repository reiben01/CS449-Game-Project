#pragma once
#include <cstddef>
#include <utility>
#include <memory>
#include "GameRecord.h"
#include "SolitaireGame.h"

// Plays a GameRecord back one event at a time on a fresh game of the recorded type, size and mode.
class Replayer {
public:
    explicit Replayer(GameRecord record);   // throws std::invalid_argument if the record can't be replayed

    bool hasNext() const { return next_ < record_.events.size(); }
    bool step();                            // applies the next event; false if there are none left
    void reset();                           // back to the starting board

    SolitaireGame& game() { return *game_; }
    const SolitaireGame& game() const { return *game_; }
    const GameRecord& record() const { return record_; }
    std::size_t position() const { return next_; }              // events applied so far
    std::size_t total() const { return record_.events.size(); }

private:
    void startFresh();
    void apply(const GameEvent& e, std::size_t index);

    GameRecord record_;
    std::unique_ptr<SolitaireGame> game_;
    std::size_t next_ = 0;
};
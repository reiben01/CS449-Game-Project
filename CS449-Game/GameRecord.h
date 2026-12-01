#pragma once
#include <string>
#include <vector>
#include "BoardType.h"
#include "GameMode.h"
#include "Move.h"

// One thing that happened during a game: a jump, or a randomization of the board.
struct GameEvent {
    enum class Kind { Jump, Randomize };

    Kind kind = Kind::Jump;
    Move move{ 0, 0, 0, 0 };     // used when kind == Jump
    std::string layout;          // Board::snapshot() after the shuffle; used when kind == Randomize

    static GameEvent jump(const Move& m) {
        GameEvent e; e.kind = Kind::Jump; e.move = m; return e;
    }
    static GameEvent randomize(const std::string& snapshot) {
        GameEvent e; e.kind = Kind::Randomize; e.layout = snapshot; return e;
    }
    bool operator==(const GameEvent& o) const {
        return kind == o.kind && move == o.move && layout == o.layout;
    }
};

// Everything needed to replay a game: how it started, then what happened in order.
struct GameRecord {
    BoardType type = BoardType::English;
    int size = 7;
    GameMode mode = GameMode::Manual;
    std::vector<GameEvent> events;

    bool operator==(const GameRecord& o) const {
        return type == o.type && size == o.size && mode == o.mode && events == o.events;
    }
};
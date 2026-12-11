#pragma once
#include <random>
#include <string>
#include <vector>
#include "CellState.h"
#include "Move.h"

class Board {
public:
    explicit Board(int size);
    virtual ~Board() = default;

    void reset();                       // all pegs except the center
    void clear();                       // test helper: empty board
    void setPeg(int r, int c);          // test helper
    int getSize() const { return size_; }
    CellState getState(int r, int c) const;
    bool isValidMove(int fr, int fc, int tr, int tc) const;
    void applyMove(int fr, int fc, int tr, int tc);   // throws std::invalid_argument if the jump is not legal
    bool hasAnyMove() const;
    std::vector<Move> allValidMoves() const;    // every legal jump on the board right now
    int countPegs() const;

    void randomize(std::mt19937& rng);          // reshuffle pegs among the holes; peg count kept
    std::string snapshot() const;               // text form of the board, rows joined by '/'
    void restore(const std::string& layout);    // throws std::invalid_argument if it doesn't fit

protected:
    virtual bool isOnBoard(int r, int c) const = 0;   // the board's shape

private:
    bool inBounds(int r, int c) const;
    int size_;
    std::vector<std::vector<CellState>> cells_;
};
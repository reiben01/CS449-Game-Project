#include "Board.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
Board::Board(int size)
    : size_(size), cells_(size, std::vector<CellState>(size, CellState::OffBoard)) {
}

bool Board::inBounds(int r, int c) const { return r >= 0 && r < size_ && c >= 0 && c < size_; }

void Board::reset() {
    for (int r = 0; r < size_; ++r)
        for (int c = 0; c < size_; ++c)
            cells_[r][c] = isOnBoard(r, c) ? CellState::Peg : CellState::OffBoard;
    cells_[size_ / 2][size_ / 2] = CellState::Empty;
}

void Board::clear() {
    for (int r = 0; r < size_; ++r)
        for (int c = 0; c < size_; ++c)
            cells_[r][c] = isOnBoard(r, c) ? CellState::Empty : CellState::OffBoard;
}

void Board::setPeg(int r, int c) { if (inBounds(r, c) && isOnBoard(r, c)) cells_[r][c] = CellState::Peg; }

CellState Board::getState(int r, int c) const {
    return inBounds(r, c) ? cells_[r][c] : CellState::OffBoard;
}

bool Board::isValidMove(int fr, int fc, int tr, int tc) const {
    int dr = tr - fr, dc = tc - fc;
    bool straightJump = (std::abs(dr) == 2 && dc == 0) || (std::abs(dc) == 2 && dr == 0);
    if (!straightJump) return false;
    return getState(fr, fc) == CellState::Peg
        && getState(fr + dr / 2, fc + dc / 2) == CellState::Peg
        && getState(tr, tc) == CellState::Empty;
}

void Board::applyMove(int fr, int fc, int tr, int tc) {   // caller checks isValidMove first
    cells_[fr][fc] = CellState::Empty;
    cells_[(fr + tr) / 2][(fc + tc) / 2] = CellState::Empty;
    cells_[tr][tc] = CellState::Peg;
}

std::vector<Move> Board::allValidMoves() const {
    static const int dirs[4][2] = { {-2, 0}, {2, 0}, {0, -2}, {0, 2} };
    std::vector<Move> moves;
    for (int r = 0; r < size_; ++r)
        for (int c = 0; c < size_; ++c)
            for (const auto& d : dirs)
                if (isValidMove(r, c, r + d[0], c + d[1]))
                    moves.push_back(Move{ r, c, r + d[0], c + d[1] });
    return moves;
}

bool Board::hasAnyMove() const { return !allValidMoves().empty(); }

int Board::countPegs() const {
    int n = 0;
    for (const auto& row : cells_) for (CellState s : row) if (s == CellState::Peg) ++n;
    return n;
}

void Board::randomize(std::mt19937& rng) {
    std::vector<std::pair<int, int>> holes;          // every hole on the board
    int pegs = 0;
    for (int r = 0; r < size_; ++r)
        for (int c = 0; c < size_; ++c)
            if (cells_[r][c] != CellState::OffBoard) {
                holes.emplace_back(r, c);
                if (cells_[r][c] == CellState::Peg) ++pegs;
            }
    std::vector<CellState> states(holes.size(), CellState::Empty);
    std::fill(states.begin(), states.begin() + pegs, CellState::Peg);
    std::shuffle(states.begin(), states.end(), rng);
    for (std::size_t i = 0; i < holes.size(); ++i)
        cells_[holes[i].first][holes[i].second] = states[i];
}

std::string Board::snapshot() const {
    std::string s;
    for (int r = 0; r < size_; ++r) {
        if (r > 0) s += '/';
        for (int c = 0; c < size_; ++c)
            s += cells_[r][c] == CellState::OffBoard ? '#'
            : cells_[r][c] == CellState::Peg ? 'o' : '.';
    }
    return s;
}

void Board::restore(const std::string& snap) {
    std::vector<std::vector<CellState>> next(size_, std::vector<CellState>(size_, CellState::OffBoard));
    int r = 0, c = 0;
    for (char ch : snap) {
        if (ch == '/') {
            if (c != size_) throw std::invalid_argument("Board layout row has the wrong length.");
            ++r; c = 0;
            continue;
        }
        if (r >= size_ || c >= size_) throw std::invalid_argument("Board layout is too large.");
        CellState s;
        if (ch == '#') s = CellState::OffBoard;
        else if (ch == '.') s = CellState::Empty;
        else if (ch == 'o') s = CellState::Peg;
        else throw std::invalid_argument("Board layout has an unknown character.");
        if ((s == CellState::OffBoard) == isOnBoard(r, c))
            throw std::invalid_argument("Board layout does not match this board's shape.");
        next[r][c] = s;
        ++c;
    }
    if (r != size_ - 1 || c != size_) throw std::invalid_argument("Board layout is too small.");
    cells_ = next;                                   // only changes the board once it is known good
}
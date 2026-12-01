#include "pch.h"
#include <random>
#include <set>
#include "BoardFactory.h"

TEST(BoardTest, NewBoardHasCenterEmptyAndRestPegs) {            // AC 3.1
    auto b = createBoard(BoardType::English, 7);
    EXPECT_EQ(CellState::Empty, b->getState(3, 3));
    EXPECT_EQ(32, b->countPegs());                              // 33 holes minus center
}

TEST(BoardTest, ValidJumpMovesPegAndRemovesJumped) {            // AC 4.1
    auto b = createBoard(BoardType::English, 7);
    ASSERT_TRUE(b->isValidMove(1, 3, 3, 3));
    b->applyMove(1, 3, 3, 3);
    EXPECT_EQ(CellState::Empty, b->getState(1, 3));
    EXPECT_EQ(CellState::Empty, b->getState(2, 3));
    EXPECT_EQ(CellState::Peg, b->getState(3, 3));
    EXPECT_EQ(31, b->countPegs());
}

TEST(BoardTest, InvalidMovesAreRejected) {                      // AC 4.2
    auto b = createBoard(BoardType::English, 7);
    EXPECT_FALSE(b->isValidMove(2, 2, 2, 4));   // lands on a filled hole
    EXPECT_FALSE(b->isValidMove(1, 3, 3, 5));   // diagonal
    EXPECT_FALSE(b->isValidMove(0, 0, 0, 2));   // off the board
    EXPECT_EQ(32, b->countPegs());              // board unchanged
}

TEST(BoardTest, AllValidMovesOnFreshBoardAreTheFourJumpsIntoCenter) {
    auto b = createBoard(BoardType::English, 7);
    std::vector<Move> moves = b->allValidMoves();
    ASSERT_EQ(4u, moves.size());
    for (const Move& m : moves) {
        EXPECT_EQ(3, m.tr);                                     // every jump lands in the center
        EXPECT_EQ(3, m.tc);
        EXPECT_TRUE(b->isValidMove(m.fr, m.fc, m.tr, m.tc));
    }
}

TEST(BoardTest, SnapshotRestoreRoundTrips) {
    auto b = createBoard(BoardType::Hexagon, 7);
    b->applyMove(b->allValidMoves()[0].fr, b->allValidMoves()[0].fc,
        b->allValidMoves()[0].tr, b->allValidMoves()[0].tc);
    std::string snap = b->snapshot();
    auto other = createBoard(BoardType::Hexagon, 7);            // fresh board, different layout
    other->restore(snap);
    EXPECT_EQ(snap, other->snapshot());
    EXPECT_EQ(b->countPegs(), other->countPegs());
}

TEST(BoardTest, RestoreRejectsLayoutsThatDoNotFit) {
    auto b = createBoard(BoardType::English, 7);
    std::string good = b->snapshot();
    EXPECT_THROW(b->restore("ooo"), std::invalid_argument);                   // too small
    EXPECT_THROW(b->restore(good + "/ooooooo"), std::invalid_argument);       // too many rows
    std::string wrongShape = good; wrongShape[0] = 'o';                      // corner must be off-board
    EXPECT_THROW(b->restore(wrongShape), std::invalid_argument);
    std::string badChar = good; badChar[3] = 'x';
    EXPECT_THROW(b->restore(badChar), std::invalid_argument);
    EXPECT_EQ(good, b->snapshot());                             // failed restores change nothing
}

TEST(BoardTest, RandomizeOnlyUsesOnBoardHoles) {                // AC 8.1
    std::mt19937 rng(7);
    for (BoardType t : { BoardType::English, BoardType::Hexagon, BoardType::Diamond }) {
        auto b = createBoard(t, 7);
        std::string before = b->snapshot();
        b->randomize(rng);
        std::string after = b->snapshot();
        ASSERT_EQ(before.size(), after.size());
        for (std::size_t i = 0; i < before.size(); ++i)
            EXPECT_EQ(before[i] == '#', after[i] == '#');       // off-board cells never change
    }
}
#include "pch.h"
#include "ManualGame.h"

namespace {
    // A board with only the pegs given, so each test controls exactly what is on it.
    void setUpPegs(ManualGame& g, std::initializer_list<std::pair<int, int>> pegs) {
        g.board().clear();
        for (auto p : pegs) g.board().setPeg(p.first, p.second);
    }
}

TEST(ManualGameTest, IsAManualGame) {
    ManualGame game;
    EXPECT_EQ(GameMode::Manual, game.mode());
}

TEST(ManualGameTest, RandomizeKeepsPegCountAndShape) {          // AC 8.1
    ManualGame game(1);
    ASSERT_TRUE(game.makeMove(1, 3, 3, 3));                     // 31 pegs left
    std::string before = game.board().snapshot();
    ASSERT_TRUE(game.randomize());
    std::string after = game.board().snapshot();
    EXPECT_EQ(31, game.board().countPegs());
    EXPECT_NE(before, after);                                   // layout really changed
    for (std::size_t i = 0; i < before.size(); ++i)
        EXPECT_EQ(before[i] == '#', after[i] == '#');
}

TEST(ManualGameTest, RandomizeLeavesAtLeastOneMove) {           // AC 8.2
    for (unsigned seed = 0; seed < 50; ++seed) {
        ManualGame game(seed);
        ASSERT_TRUE(game.randomize());
        EXPECT_TRUE(game.board().hasAnyMove()) << "seed " << seed;
        EXPECT_FALSE(game.isGameOver()) << "seed " << seed;
    }
}

TEST(ManualGameTest, RandomizeIsRefusedAfterGameOver) {         // AC 8.3
    ManualGame game;
    setUpPegs(game, { {3, 1}, {3, 2} });
    ASSERT_TRUE(game.makeMove(3, 1, 3, 3));                     // solved, game over
    std::string before = game.board().snapshot();
    EXPECT_FALSE(game.randomize());
    EXPECT_EQ(before, game.board().snapshot());
}

TEST(ManualGameTest, GameCanBePlayedOnAfterRandomize) {         // AC 8.2
    ManualGame game(3);
    ASSERT_TRUE(game.randomize());
    std::vector<Move> moves = game.board().allValidMoves();
    ASSERT_FALSE(moves.empty());
    EXPECT_TRUE(game.makeMove(moves[0].fr, moves[0].fc, moves[0].tr, moves[0].tc));
}
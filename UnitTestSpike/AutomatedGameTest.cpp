#include "pch.h"
#include "AutomatedGame.h"

TEST(AutomatedGameTest, IsAnAutomatedGame) {
    AutomatedGame game;
    EXPECT_EQ(GameMode::Automated, game.mode());
}

TEST(AutomatedGameTest, AutoMoveMakesOneValidJump) {            // AC 6.1
    AutomatedGame game(1);
    ASSERT_EQ(32, game.board().countPegs());
    EXPECT_TRUE(game.autoMove());
    EXPECT_EQ(31, game.board().countPegs());                    // exactly one peg was jumped
    EXPECT_EQ(CellState::Peg, game.board().getState(3, 3));    // the first jump must land in the center
}

TEST(AutomatedGameTest, AutoMoveDoesNothingAfterGameOver) {     // AC 6.3
    AutomatedGame game(1);
    game.board().clear();
    game.board().setPeg(3, 1); game.board().setPeg(3, 2);
    ASSERT_TRUE(game.autoMove());                               // the only legal jump: game over
    ASSERT_TRUE(game.isGameOver());
    std::string before = game.board().snapshot();
    EXPECT_FALSE(game.autoMove());
    EXPECT_EQ(before, game.board().snapshot());
}

TEST(AutomatedGameTest, PlayToEndReachesGameOver) {             // AC 7.1
    AutomatedGame game(5);
    int moves = game.playToEnd();
    EXPECT_GT(moves, 0);
    EXPECT_TRUE(game.isGameOver());
    EXPECT_FALSE(game.board().hasAnyMove() && game.board().countPegs() > 1);
    EXPECT_EQ(32 - moves, game.board().countPegs());            // every move removes exactly one peg
}

TEST(AutomatedGameTest, SinglePegLeftIsReportedAsSolved) {      // AC 7.2
    AutomatedGame game(1);
    game.board().clear();
    game.board().setPeg(3, 1); game.board().setPeg(3, 2);
    EXPECT_EQ(1, game.playToEnd());
    EXPECT_TRUE(game.isGameOver());
    EXPECT_TRUE(game.isSolved());
}

TEST(AutomatedGameTest, SameSeedGivesSameGame) {
    AutomatedGame a(42), b(42);
    a.playToEnd(); b.playToEnd();
    EXPECT_EQ(a.board().snapshot(), b.board().snapshot());
    EXPECT_TRUE(a.record() == b.record());
}

TEST(AutomatedGameTest, PlaysToEndOnEveryBoardType) {
    for (BoardType t : { BoardType::English, BoardType::Hexagon, BoardType::Diamond }) {
        AutomatedGame game(9);
        game.setBoardType(t);
        game.newGame();
        EXPECT_GT(game.playToEnd(), 0);
        EXPECT_TRUE(game.isGameOver());
    }
}
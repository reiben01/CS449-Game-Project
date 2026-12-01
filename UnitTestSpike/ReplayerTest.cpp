#include "pch.h"
#include <sstream>
#include <stdexcept>
#include "AutomatedGame.h"
#include "GameRecordIO.h"
#include "ManualGame.h"
#include "Replayer.h"

TEST(ReplayerTest, ReplayReproducesFinalBoard) {                // AC 10.1
    AutomatedGame original(11);
    original.playToEnd();

    Replayer replay(original.record());
    while (replay.step()) {}
    EXPECT_EQ(original.board().snapshot(), replay.game().board().snapshot());
    EXPECT_EQ(original.isGameOver(), replay.game().isGameOver());
    EXPECT_EQ(original.isSolved(), replay.game().isSolved());
}

TEST(ReplayerTest, StepAppliesOneEventAtATime) {                // AC 10.1
    ManualGame original;
    ASSERT_TRUE(original.makeMove(1, 3, 3, 3));
    std::vector<Move> m = original.board().allValidMoves();
    ASSERT_TRUE(original.makeMove(m[0].fr, m[0].fc, m[0].tr, m[0].tc));

    Replayer replay(original.record());
    EXPECT_EQ(32, replay.game().board().countPegs());           // starts on the fresh board
    EXPECT_TRUE(replay.step());
    EXPECT_EQ(31, replay.game().board().countPegs());
    EXPECT_EQ(1u, replay.position());
    EXPECT_TRUE(replay.step());
    EXPECT_EQ(30, replay.game().board().countPegs());
    EXPECT_FALSE(replay.hasNext());
}

TEST(ReplayerTest, ReplayIncludesRandomizeEvents) {             // AC 10.1
    ManualGame original(21);
    ASSERT_TRUE(original.makeMove(1, 3, 3, 3));
    ASSERT_TRUE(original.randomize());
    std::vector<Move> m = original.board().allValidMoves();
    ASSERT_TRUE(original.makeMove(m[0].fr, m[0].fc, m[0].tr, m[0].tc));

    Replayer replay(original.record());
    while (replay.step()) {}
    EXPECT_EQ(original.board().snapshot(), replay.game().board().snapshot());
}

TEST(ReplayerTest, AutomatedGameReplayMatches) {                // AC 10.1
    AutomatedGame original(33);
    original.playToEnd();
    std::stringstream text;                                     // go through the text format too
    GameRecordIO::write(original.record(), text);
    Replayer replay(GameRecordIO::read(text));
    EXPECT_EQ(GameMode::Automated, replay.game().mode());
    while (replay.step()) {}
    EXPECT_EQ(original.board().snapshot(), replay.game().board().snapshot());
}

TEST(ReplayerTest, ResetReturnsToStartingBoard) {               // AC 10.1
    AutomatedGame original(2);
    original.playToEnd();
    Replayer replay(original.record());
    while (replay.step()) {}
    replay.reset();
    EXPECT_EQ(0u, replay.position());
    EXPECT_EQ(32, replay.game().board().countPegs());
    EXPECT_TRUE(replay.hasNext());
}

TEST(ReplayerTest, StepAfterEndReturnsFalse) {                  // AC 10.3
    ManualGame original;
    ASSERT_TRUE(original.makeMove(1, 3, 3, 3));
    Replayer replay(original.record());
    EXPECT_TRUE(replay.step());
    EXPECT_FALSE(replay.step());
    EXPECT_FALSE(replay.step());
}

TEST(ReplayerTest, RecordWithIllegalMoveIsRejected) {           // AC 10.2
    GameRecord rec;                                             // English 7x7, Manual
    rec.events.push_back(GameEvent::jump(Move{ 2, 2, 2, 4 }));  // lands on a filled hole
    EXPECT_THROW(Replayer replay(rec), std::invalid_argument);
}

TEST(ReplayerTest, RecordWithBadLayoutIsRejected) {             // AC 10.2
    GameRecord rec;
    rec.events.push_back(GameEvent::randomize("ooo"));
    EXPECT_THROW(Replayer replay(rec), std::invalid_argument);
}
#include "pch.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include "AutomatedGame.h"
#include "GameRecordIO.h"
#include "ManualGame.h"

TEST(GameRecordTest, RecordHoldsHeaderAndMovesInOrder) {        // AC 9.1
    ManualGame game;
    game.setBoardType(BoardType::Hexagon);
    game.setBoardSize(9);
    game.newGame();
    std::vector<Move> first = game.board().allValidMoves();
    ASSERT_FALSE(first.empty());
    ASSERT_TRUE(game.makeMove(first[0].fr, first[0].fc, first[0].tr, first[0].tc));
    std::vector<Move> second = game.board().allValidMoves();
    ASSERT_FALSE(second.empty());
    ASSERT_TRUE(game.makeMove(second[0].fr, second[0].fc, second[0].tr, second[0].tc));

    const GameRecord& rec = game.record();
    EXPECT_EQ(BoardType::Hexagon, rec.type);
    EXPECT_EQ(9, rec.size);
    EXPECT_EQ(GameMode::Manual, rec.mode);
    ASSERT_EQ(2u, rec.events.size());
    EXPECT_TRUE(rec.events[0].move == first[0]);
    EXPECT_TRUE(rec.events[1].move == second[0]);
}

TEST(GameRecordTest, InvalidMovesAreNotRecorded) {              // AC 9.1
    ManualGame game;
    EXPECT_FALSE(game.makeMove(2, 2, 2, 4));
    EXPECT_TRUE(game.record().events.empty());
}

TEST(GameRecordTest, RandomizeIsRecorded) {                     // AC 9.1
    ManualGame game(2);
    ASSERT_TRUE(game.makeMove(1, 3, 3, 3));
    ASSERT_TRUE(game.randomize());
    ASSERT_EQ(2u, game.record().events.size());
    EXPECT_EQ(GameEvent::Kind::Randomize, game.record().events[1].kind);
    EXPECT_EQ(game.board().snapshot(), game.record().events[1].layout);
}

TEST(GameRecordTest, NewGameStartsFreshRecord) {                // AC 9.3
    ManualGame game;
    ASSERT_TRUE(game.makeMove(1, 3, 3, 3));
    ASSERT_EQ(1u, game.record().events.size());
    game.setBoardType(BoardType::Diamond);
    game.newGame();
    EXPECT_TRUE(game.record().events.empty());
    EXPECT_EQ(BoardType::Diamond, game.record().type);
}

TEST(GameRecordTest, AutomatedGameRecordsItsMode) {             // AC 9.1
    AutomatedGame game(4);
    game.playToEnd();
    EXPECT_EQ(GameMode::Automated, game.record().mode);
    EXPECT_FALSE(game.record().events.empty());
}

TEST(GameRecordTest, WriteThenReadRoundTrips) {                 // AC 9.2
    ManualGame game(6);
    ASSERT_TRUE(game.makeMove(1, 3, 3, 3));
    ASSERT_TRUE(game.randomize());
    std::vector<Move> m = game.board().allValidMoves();
    ASSERT_TRUE(game.makeMove(m[0].fr, m[0].fc, m[0].tr, m[0].tc));

    std::stringstream text;
    GameRecordIO::write(game.record(), text);
    GameRecord back = GameRecordIO::read(text);
    EXPECT_TRUE(game.record() == back);
}

TEST(GameRecordTest, WrittenTextIsHumanReadable) {              // AC 9.2
    ManualGame game;
    ASSERT_TRUE(game.makeMove(1, 3, 3, 3));
    std::stringstream text;
    GameRecordIO::write(game.record(), text);
    EXPECT_EQ("SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3 3\nEND\n", text.str());
}

TEST(GameRecordTest, SaveToFileCreatesReadableFile) {           // AC 9.2
    AutomatedGame game(8);
    game.playToEnd();
    const std::string path = "sprint3_test_record.txt";
    GameRecordIO::saveToFile(game.record(), path);
    GameRecord back = GameRecordIO::loadFromFile(path);
    std::remove(path.c_str());
    EXPECT_TRUE(game.record() == back);
}

TEST(GameRecordTest, ReadAcceptsWindowsLineEndings) {           // AC 10.1
    std::stringstream text("SOLITAIRE-RECORD 1\r\nTYPE English\r\nSIZE 7\r\nMODE Manual\r\nMOVE 1 3 3 3\r\nEND\r\n");
    GameRecord rec = GameRecordIO::read(text);
    ASSERT_EQ(1u, rec.events.size());
}

TEST(GameRecordTest, MalformedFileIsRejected) {                 // AC 10.2
    const char* bad[] = {
        "",                                                                       // empty file
        "hello world\n",                                                          // not a record
        "SOLITAIRE-RECORD 1\nTYPE Round\nSIZE 7\nMODE Manual\nEND\n",             // unknown type
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 6\nMODE Manual\nEND\n",           // even size
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Robot\nEND\n",            // unknown mode
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3\nEND\n",   // too few numbers
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3 9\nEND\n", // off the board
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nJUMP 1 3 3 3\nEND\n", // unknown line
        "SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3 3\n",      // no END (cut off)
    };
    for (const char* text : bad) {
        std::stringstream in(text);
        EXPECT_THROW(GameRecordIO::read(in), std::runtime_error) << text;
    }
}

TEST(GameRecordTest, MissingFileThrows) {                       // AC 10.2
    EXPECT_THROW(GameRecordIO::loadFromFile("no_such_folder/no_such_file.txt"), std::runtime_error);
}
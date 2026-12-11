#include "pch.h"
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include "AutomatedGame.h"
#include "BoardFactory.h"
#include "GameRecordIO.h"
#include "ManualGame.h"
#include "Replayer.h"
#include "SolitaireGame.h"

// ---- Board: design by contract --------------------------------------------------------------

TEST(BoardTest, ApplyMoveRejectsIllegalJump) {
    auto b = createBoard(BoardType::English, 7);
    std::string before = b->snapshot();
    EXPECT_THROW(b->applyMove(3, 3, 3, 5), std::invalid_argument);    // starts on an empty hole
    EXPECT_THROW(b->applyMove(-1, 3, 1, 3), std::invalid_argument);   // starts off the grid
    EXPECT_EQ(before, b->snapshot());                                 // nothing changed
}

TEST(BoardTest, HasAnyMoveMatchesAllValidMoves) {
    auto b = createBoard(BoardType::English, 7);
    EXPECT_TRUE(b->hasAnyMove());               // fresh board: four jumps into the center
    b->clear();
    EXPECT_FALSE(b->hasAnyMove());              // no pegs at all
    b->setPeg(3, 0); b->setPeg(3, 6);
    EXPECT_FALSE(b->hasAnyMove());              // two pegs that are not neighbors
    b->setPeg(3, 1);
    EXPECT_TRUE(b->hasAnyMove());               // (3,0) can jump (3,1) into the empty (3,2)
    EXPECT_EQ(b->hasAnyMove(), !b->allValidMoves().empty());
}

TEST(BoardTest, ShapesAreSymmetricAtEverySize) {
    // All three shapes must look the same after a quarter turn, and start with the center empty.
    for (BoardType t : { BoardType::English, BoardType::Hexagon, BoardType::Diamond })
        for (int size = 5; size <= 15; size += 2) {
            auto b = createBoard(t, size);
            for (int r = 0; r < size; ++r)
                for (int c = 0; c < size; ++c)
                    EXPECT_EQ(b->getState(r, c) == CellState::OffBoard,
                        b->getState(c, size - 1 - r) == CellState::OffBoard)
                    << "type " << static_cast<int>(t) << " size " << size << " at " << r << "," << c;
            EXPECT_EQ(CellState::Empty, b->getState(size / 2, size / 2));
        }
}

// ---- SolitaireGame: a recorded layout must obey the same rules as Randomize -------------------

TEST(SolitaireGameTest, RecordedLayoutIsRejectedAfterGameOver) {    // AC 8.3 applies to replay too
    ManualGame game;
    game.board().clear();
    game.board().setPeg(3, 1); game.board().setPeg(3, 2);
    ASSERT_TRUE(game.makeMove(3, 1, 3, 3));                         // solved, game over
    std::string before = game.board().snapshot();
    EXPECT_THROW(game.applyRecordedLayout(before), std::invalid_argument);   // even a well-formed layout
    EXPECT_EQ(before, game.board().snapshot());
    EXPECT_TRUE(game.isGameOver());                                 // still over
}

TEST(SolitaireGameTest, RecordedLayoutMustKeepThePegCount) {
    ManualGame game;                                                // 32 pegs
    std::string before = game.board().snapshot();
    std::string moreHoles = before;
    moreHoles[moreHoles.find('o')] = '.';                           // 31 pegs: well-formed but not a shuffle
    EXPECT_THROW(game.applyRecordedLayout(moreHoles), std::invalid_argument);
    EXPECT_EQ(before, game.board().snapshot());                     // the failed apply changed nothing
    EXPECT_TRUE(game.record().events.empty());                      // and logged nothing
}

TEST(SolitaireGameTest, RecordedLayoutMustLeaveAMove) {
    ManualGame game;
    game.board().clear();
    game.board().setPeg(3, 1); game.board().setPeg(3, 2);           // playable: (3,1) can jump (3,2)
    auto dead = createBoard(BoardType::English, 7);
    dead->clear(); dead->setPeg(3, 0); dead->setPeg(3, 6);          // same peg count, but no jump exists
    std::string before = game.board().snapshot();
    EXPECT_THROW(game.applyRecordedLayout(dead->snapshot()), std::invalid_argument);
    EXPECT_EQ(before, game.board().snapshot());
}

TEST(SolitaireGameTest, NumberTooBigForAnIntGetsTheRangeMessage) {  // AC 1.2
    try {
        SolitaireGame::parseSize("99999999999");
        FAIL() << "expected std::invalid_argument";
    }
    catch (const std::invalid_argument& e) {
        EXPECT_NE(std::string::npos, std::string(e.what()).find("5 to 15"));   // not "must be a number"
    }
}

// ---- Replayer: malicious record files ---------------------------------------------------------

TEST(ReplayerTest, RandomizeAfterGameOverIsRejected) {              // AC 10.2
    AutomatedGame original(5);
    original.playToEnd();
    ASSERT_TRUE(original.isGameOver());
    GameRecord rec = original.record();
    rec.events.push_back(GameEvent::randomize(original.board().snapshot()));   // game already over
    EXPECT_THROW(Replayer replay(rec), std::invalid_argument);
}

TEST(ReplayerTest, RandomizeThatAddsPegsIsRejected) {              // AC 10.2
    GameRecord rec;                                                 // English 7, Manual, 32 pegs at the start
    ManualGame game;
    std::string layout = game.board().snapshot();
    layout[layout.find('.')] = 'o';                                 // all holes full: 33 pegs, not a shuffle
    rec.events.push_back(GameEvent::randomize(layout));
    EXPECT_THROW(Replayer replay(rec), std::invalid_argument);
}

// ---- GameRecordIO ---------------------------------------------------------------------------

TEST(GameRecordTest, EveryBoardTypeSurvivesWriteThenRead) {         // AC 9.2
    for (BoardType t : { BoardType::English, BoardType::Hexagon, BoardType::Diamond }) {
        ManualGame game(3);
        game.setBoardType(t);
        game.newGame();
        std::vector<Move> m = game.board().allValidMoves();
        ASSERT_TRUE(game.makeMove(m[0].fr, m[0].fc, m[0].tr, m[0].tc));
        std::stringstream text;
        GameRecordIO::write(game.record(), text);
        EXPECT_TRUE(game.record() == GameRecordIO::read(text)) << "board type " << static_cast<int>(t);
    }
}

TEST(GameRecordTest, GarbageAfterEndIsIgnoredAndExtraNumbersAreRejected) {   // AC 10.2
    std::stringstream ok("SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3 3\nEND\nrubbish\n");
    EXPECT_EQ(1u, GameRecordIO::read(ok).events.size());
    std::stringstream bad("SOLITAIRE-RECORD 1\nTYPE English\nSIZE 7\nMODE Manual\nMOVE 1 3 3 3 5\nEND\n");
    EXPECT_THROW(GameRecordIO::read(bad), std::runtime_error);      // five numbers
}

// Fuzzing: damage a valid record file thousands of random ways. Reading and replaying may refuse
// the file (runtime_error / invalid_argument) but must never crash or throw anything else.
TEST(GameRecordTest, MutatedRecordFilesNeverCrashReadOrReplay) {
    ManualGame game(12);
    ASSERT_TRUE(game.randomize());
    std::vector<Move> m = game.board().allValidMoves();
    ASSERT_TRUE(game.makeMove(m[0].fr, m[0].fc, m[0].tr, m[0].tc));
    std::stringstream out;
    GameRecordIO::write(game.record(), out);
    const std::string original = out.str();

    std::mt19937 rng(2026);                                         // fixed seed: a failure can be reproduced
    const std::string alphabet = "oO.#/ \n\r0123456789-MOVERANDIZSPEGXT";
    int accepted = 0, refused = 0;
    for (int i = 0; i < 20000; ++i) {
        std::string text = original;
        int edits = 1 + static_cast<int>(rng() % 4);
        for (int e = 0; e < edits && !text.empty(); ++e) {
            std::size_t pos = rng() % text.size();
            switch (rng() % 3) {
            case 0: text.erase(pos, 1 + rng() % 3); break;
            case 1: text.insert(pos, 1, alphabet[rng() % alphabet.size()]); break;
            default: text[pos] = alphabet[rng() % alphabet.size()]; break;
            }
        }
        try {
            std::stringstream in(text);
            Replayer replay(GameRecordIO::read(in));
            while (replay.step()) {}
            ++accepted;
        }
        catch (const std::runtime_error&) { ++refused; }
        catch (const std::invalid_argument&) { ++refused; }
    }
    EXPECT_GT(refused, 1000);                                       // most damage is caught...
    EXPECT_GT(accepted, 0);                                         // ...but harmless damage (extra blanks) is tolerated
    std::cout << "  fuzz: " << accepted << " accepted, " << refused << " refused\n";
}

// ---- ManualGame -----------------------------------------------------------------------------

TEST(ManualGameTest, RandomizeLeavesBoardAloneWhenNoPlayableLayoutExists) {   // AC 8.2 (edge case)
    ManualGame game(1);
    game.board().clear();
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 7; ++c) game.board().setPeg(r, c);      // every hole full: no shuffle can have a move
    std::string before = game.board().snapshot();
    EXPECT_FALSE(game.randomize());
    EXPECT_EQ(before, game.board().snapshot());                     // restored exactly
    EXPECT_TRUE(game.record().events.empty());                      // nothing logged
}

// ---- AutomatedGame: property test -----------------------------------------------------------

// For every board type and size, a random game follows the rules all the way to the end.
TEST(AutomatedGameTest, RandomGamesKeepTheRulesOnEveryTypeAndSize) {
    for (BoardType t : { BoardType::English, BoardType::Hexagon, BoardType::Diamond })
        for (int size = 5; size <= 15; size += 2)
            for (unsigned seed = 0; seed < 5; ++seed) {
                AutomatedGame game(seed);
                game.setBoardType(t);
                game.setBoardSize(size);
                game.newGame();
                const int start = game.board().countPegs();
                const int moves = game.playToEnd();
                SCOPED_TRACE(testing::Message() << "type " << static_cast<int>(t) << " size " << size << " seed " << seed);
                EXPECT_TRUE(game.isGameOver());
                EXPECT_EQ(start - moves, game.board().countPegs());        // each jump removes exactly one peg
                EXPECT_GE(game.board().countPegs(), 1);
                EXPECT_EQ(static_cast<std::size_t>(moves), game.record().events.size());
                Replayer replay(game.record());                           // and the record replays to the same end
                while (replay.step()) {}
                EXPECT_EQ(game.board().snapshot(), replay.game().board().snapshot());
            }
}
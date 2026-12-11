#pragma once
#include <memory>
#include <string>
#include "Board.h"
#include "BoardType.h"
#include "GameMode.h"
#include "GameRecord.h"

// Common base for ManualGame and AutomatedGame: the board, the rules, game over, and recording.
class SolitaireGame {
public:
    static constexpr int MinSize = 5, MaxSize = 15, DefaultSize = 7;

    virtual ~SolitaireGame() = default;
    virtual GameMode mode() const = 0;               // each subclass says which mode it is

    static bool isValidSize(int s);
    static int parseSize(const std::string& text);   // throws std::invalid_argument

    void setBoardSize(int s);                        // applies on next newGame()
    void setBoardType(BoardType t);
    int selectedSize() const { return selectedSize_; }
    BoardType selectedType() const { return selectedType_; }

    void newGame();
    bool makeMove(int fr, int fc, int tr, int tc);
    bool isGameOver() const { return gameOver_; }
    bool isSolved() const { return gameOver_ && board_->countPegs() == 1; }
    Board& board() { return *board_; }
    const Board& board() const { return *board_; }

    const GameRecord& record() const { return record_; }          // header + every event so far
    void applyRecordedLayout(const std::string& layout);          // used by replay; throws std::invalid_argument

protected:
    SolitaireGame() = default;                       // only subclasses can be created
    void finishLayoutChange();                       // re-check game over and log a Randomize event

private:
    void updateGameOver();                           // over when one peg is left or no jump exists
    BoardType selectedType_ = BoardType::English;   // default type
    int selectedSize_ = DefaultSize;
    std::unique_ptr<Board> board_;
    bool gameOver_ = false;
    GameRecord record_;
};
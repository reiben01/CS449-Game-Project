#include "SolitaireGame.h"
#include "BoardFactory.h"
#include <cctype>
#include <stdexcept>

bool SolitaireGame::isValidSize(int s) { return s >= MinSize && s <= MaxSize && s % 2 == 1; }

int SolitaireGame::parseSize(const std::string& text) {
    int value = 0; std::size_t pos = 0;
    try { value = std::stoi(text, &pos); }
    catch (const std::out_of_range&) { throw std::invalid_argument("Board size must be odd, from 5 to 15."); }   // e.g. 99999999999
    catch (const std::invalid_argument&) { throw std::invalid_argument("Board size must be a number."); }
    while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos;
    if (pos != text.size()) throw std::invalid_argument("Board size must be a number.");
    if (!isValidSize(value))
        throw std::invalid_argument("Board size must be odd, from 5 to 15.");
    return value;
}

void SolitaireGame::setBoardSize(int s) {
    if (!isValidSize(s)) throw std::invalid_argument("Invalid board size.");
    selectedSize_ = s;
}
void SolitaireGame::setBoardType(BoardType t) { selectedType_ = t; }

void SolitaireGame::newGame() {
    board_ = createBoard(selectedType_, selectedSize_);
    gameOver_ = false;
    record_ = GameRecord();                          // fresh record: header only, no events yet
    record_.type = selectedType_;
    record_.size = selectedSize_;
    record_.mode = mode();                           // subclass constructors call newGame()
}

bool SolitaireGame::makeMove(int fr, int fc, int tr, int tc) {
    if (gameOver_ || !board_->isValidMove(fr, fc, tr, tc)) return false;
    board_->applyMove(fr, fc, tr, tc);
    updateGameOver();
    record_.events.push_back(GameEvent::jump(Move{ fr, fc, tr, tc }));
    return true;
}

void SolitaireGame::applyRecordedLayout(const std::string& layout) {
    // Same rules as ManualGame::randomize(): never after game over, same peg count, still playable.
    if (gameOver_) throw std::invalid_argument("The layout changed after the game was over.");
    const std::string before = board_->snapshot();
    const int pegsBefore = board_->countPegs();
    board_->restore(layout);                         // throws before changing anything if it doesn't fit
    if (board_->countPegs() != pegsBefore || !board_->hasAnyMove()) {
        board_->restore(before);                     // not something Randomize could have made: undo it
        throw std::invalid_argument("The layout is not a valid shuffle of the current board.");
    }
    finishLayoutChange();
}

void SolitaireGame::finishLayoutChange() {
    updateGameOver();
    record_.events.push_back(GameEvent::randomize(board_->snapshot()));
}

void SolitaireGame::updateGameOver() {
    gameOver_ = board_->countPegs() == 1 || !board_->hasAnyMove();
}
#include "SolitaireGame.h"
#include "BoardFactory.h"
#include <cctype>
#include <stdexcept>

bool SolitaireGame::isValidSize(int s) { return s >= MinSize && s <= MaxSize && s % 2 == 1; }

int SolitaireGame::parseSize(const std::string& text) {
    int value = 0; std::size_t pos = 0;
    try { value = std::stoi(text, &pos); }
    catch (const std::exception&) { throw std::invalid_argument("Board size must be a number."); }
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
    gameOver_ = board_->countPegs() == 1 || !board_->hasAnyMove();
    record_.events.push_back(GameEvent::jump(Move{ fr, fc, tr, tc }));
    return true;
}

void SolitaireGame::applyRecordedLayout(const std::string& snapshot) {
    board_->restore(snapshot);                       // throws before changing anything if it doesn't fit
    finishLayoutChange();
}

void SolitaireGame::finishLayoutChange() {
    gameOver_ = board_->countPegs() == 1 || !board_->hasAnyMove();
    record_.events.push_back(GameEvent::randomize(board_->snapshot()));
}
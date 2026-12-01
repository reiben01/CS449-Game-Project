#pragma once
#include <memory>
#include <QWidget>
#include "BoardType.h"
#include "GameMode.h"
#include "Replayer.h"
#include "SolitaireGame.h"
class QCheckBox; class QLabel; class QLineEdit; class QPushButton; class QTimer; class BoardWidget;

class SolitaireWindow : public QWidget {
    Q_OBJECT
public:
    explicit SolitaireWindow(QWidget* parent = nullptr);
private slots:
    void onNewGame();
    void onRandomize();
    void onAutoplay();
    void onReplay();
    void onTimerTick();
    void saveRecordIfEnabled();
private:
    enum class Activity { Idle, Autoplay, Replay };

    void startGame();                 // builds a new game from the chosen mode, type and size
    void stopActivity();              // stops the timer and drops any replay
    void refreshControls();           // enables/disables buttons and board clicks
    void finishAutoplay();
    void finishReplay();

    std::unique_ptr<SolitaireGame> game_;     // the live game (a ManualGame or an AutomatedGame)
    std::unique_ptr<Replayer> replayer_;      // set only while a replay is on screen
    Activity activity_ = Activity::Idle;
    GameMode mode_ = GameMode::Manual;        // chosen settings; they apply on the next New Game
    BoardType type_ = BoardType::English;
    int size_ = SolitaireGame::DefaultSize;

    QLineEdit* sizeEdit_;
    QLabel* status_;
    BoardWidget* boardWidget_;
    QPushButton* randomizeBtn_;
    QPushButton* autoplayBtn_;
    QCheckBox* recordBox_;
    QTimer* timer_;
};
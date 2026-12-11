#include "SolitaireWindow.h"
#include "AutomatedGame.h"
#include "BoardWidget.h"
#include "GameFactory.h"
#include "GameRecordIO.h"
#include "ManualGame.h"
#include <QButtonGroup>
#include <QCheckBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTimer>
#include <QVBoxLayout>
#include <stdexcept>
#include <utility>

SolitaireWindow::SolitaireWindow(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("Welcome to Peg Solitaire!"));

    sizeEdit_ = new QLineEdit(QString::number(SolitaireGame::DefaultSize));
    sizeEdit_->setMaximumWidth(60);
    auto* english = new QRadioButton("English");
    auto* hexagon = new QRadioButton("Hexagon");
    auto* diamond = new QRadioButton("Diamond");
    english->setChecked(true);                                   // default type
    auto* manual = new QRadioButton("Manual");
    auto* automated = new QRadioButton("Automated");
    manual->setChecked(true);                                    // default mode
    // Radio buttons that share a parent are exclusive with each other, so the two
    // sets need their own groups or Manual/Automated would fight with the board types.
    auto* typeGroup = new QButtonGroup(this);
    typeGroup->addButton(english); typeGroup->addButton(hexagon); typeGroup->addButton(diamond);
    auto* modeGroup = new QButtonGroup(this);
    modeGroup->addButton(manual); modeGroup->addButton(automated);

    auto* newGameBtn = new QPushButton("New Game");
    randomizeBtn_ = new QPushButton("Randomize");
    autoplayBtn_ = new QPushButton("Autoplay");
    auto* replayBtn = new QPushButton("Replay...");
    recordBox_ = new QCheckBox("Record game");

    auto* top = new QHBoxLayout();
    top->addWidget(new QLabel("Board size")); top->addWidget(sizeEdit_);
    top->addWidget(new QLabel("Board Type"));
    top->addWidget(english); top->addWidget(hexagon); top->addWidget(diamond);
    top->addWidget(newGameBtn); top->addStretch();
    mainLayout->addLayout(top);

    auto* second = new QHBoxLayout();
    second->addWidget(new QLabel("Game mode"));
    second->addWidget(manual); second->addWidget(automated);
    second->addWidget(recordBox_);
    second->addWidget(randomizeBtn_); second->addWidget(autoplayBtn_); second->addWidget(replayBtn);
    second->addStretch();
    mainLayout->addLayout(second);

    boardWidget_ = new BoardWidget(nullptr, this);
    mainLayout->addWidget(boardWidget_, 1);
    status_ = new QLabel("Choose settings and click New Game.");
    mainLayout->addWidget(status_);

    timer_ = new QTimer(this);

    connect(english, &QRadioButton::clicked, this, [this] { type_ = BoardType::English; });
    connect(hexagon, &QRadioButton::clicked, this, [this] { type_ = BoardType::Hexagon; });
    connect(diamond, &QRadioButton::clicked, this, [this] { type_ = BoardType::Diamond; });
    connect(manual, &QRadioButton::clicked, this, [this] {
        mode_ = GameMode::Manual;
        status_->setText("Manual mode chosen. Click New Game to start a game in this mode.");
        });
    connect(automated, &QRadioButton::clicked, this, [this] {
        mode_ = GameMode::Automated;
        status_->setText("Automated mode chosen. Click New Game to start a game in this mode.");
        });
    connect(newGameBtn, &QPushButton::clicked, this, &SolitaireWindow::onNewGame);
    connect(randomizeBtn_, &QPushButton::clicked, this, &SolitaireWindow::onRandomize);
    connect(autoplayBtn_, &QPushButton::clicked, this, &SolitaireWindow::onAutoplay);
    connect(replayBtn, &QPushButton::clicked, this, &SolitaireWindow::onReplay);
    connect(timer_, &QTimer::timeout, this, &SolitaireWindow::onTimerTick);
    connect(boardWidget_, &BoardWidget::statusChanged, status_, &QLabel::setText);
    connect(boardWidget_, &BoardWidget::gameFinished, this, &SolitaireWindow::saveRecordIfEnabled);
    connect(boardWidget_, &BoardWidget::gameFinished, this, &SolitaireWindow::refreshControls);

    startGame();                                                 // show a board from the start
}

void SolitaireWindow::startGame() {
    boardWidget_->setGame(nullptr);                              // stop drawing before the old game or replay is destroyed
    stopActivity();
    game_ = createGame(mode_);                                   // ManualGame or AutomatedGame
    game_->setBoardType(type_);
    game_->setBoardSize(size_);
    game_->newGame();
    boardWidget_->setGame(game_.get());                          // draw the new game
    refreshControls();
}

void SolitaireWindow::stopActivity() {
    timer_->stop();
    activity_ = Activity::Idle;
    replayer_.reset();
}

void SolitaireWindow::refreshControls() {
    bool replaying = replayer_ != nullptr;
    bool manualGame = !replaying && game_->mode() == GameMode::Manual;
    bool autoGame = !replaying && game_->mode() == GameMode::Automated;
    bool over = game_->isGameOver();
    boardWidget_->setInteractive(manualGame);
    randomizeBtn_->setEnabled(manualGame && !over);
    autoplayBtn_->setEnabled(autoGame && !over);
    autoplayBtn_->setText(activity_ == Activity::Autoplay ? "Pause" : "Autoplay");
}

void SolitaireWindow::onNewGame() {
    int wanted;
    try {
        wanted = SolitaireGame::parseSize(sizeEdit_->text().toStdString());
    }
    catch (const std::invalid_argument& ex) {
        status_->setText(QString("Error: ") + ex.what());        // no new game starts
        sizeEdit_->setText(QString::number(size_));              // last valid size stays
        return;
    }
    size_ = wanted;
    startGame();
    status_->setText(mode_ == GameMode::Automated
        ? "New automated game started. Click Autoplay."
        : "New game started. Click a peg, then an empty hole.");
}

void SolitaireWindow::onRandomize() {
    auto* manualGame = dynamic_cast<ManualGame*>(game_.get());
    if (!manualGame || replayer_) return;
    if (manualGame->randomize()) status_->setText("Board randomized.");
    else status_->setText("Could not randomize the board.");
    boardWidget_->clearSelection();
    boardWidget_->update();
    refreshControls();
}

void SolitaireWindow::onAutoplay() {
    if (activity_ == Activity::Autoplay) {                       // second click pauses
        timer_->stop();
        activity_ = Activity::Idle;
        status_->setText("Autoplay paused.");
    }
    else {
        activity_ = Activity::Autoplay;
        timer_->start(300);                                      // one move every 300 ms
        status_->setText("Autoplay running...");
    }
    refreshControls();
}

void SolitaireWindow::onReplay() {
    QString path = QFileDialog::getOpenFileName(this, "Open a recorded game", "recordings",
        "Text files (*.txt);;All files (*)");
    if (path.isEmpty()) return;                                  // cancelled
    std::unique_ptr<Replayer> loaded;
    try {
        loaded = std::make_unique<Replayer>(GameRecordIO::loadFromFile(path.toStdString()));
    }
    catch (const std::exception& ex) {
        status_->setText(QString("Error: could not replay. ") + ex.what());   // nothing changes
        return;
    }
    timer_->stop();                     // only now leave the current game
    boardWidget_->setGame(nullptr);     // the previous replay's game is about to be destroyed
    replayer_ = std::move(loaded);
    boardWidget_->setGame(&replayer_->game());
    if (!replayer_->hasNext()) { finishReplay(); return; }
    activity_ = Activity::Replay;
    refreshControls();
    status_->setText(QString("Replaying %1 events...").arg(replayer_->total()));
    timer_->start(500);
}

void SolitaireWindow::onTimerTick() {
    if (activity_ == Activity::Autoplay) {
        auto* autoGame = dynamic_cast<AutomatedGame*>(game_.get());
        bool moved = autoGame && autoGame->autoMove();
        boardWidget_->update();
        if (!moved || game_->isGameOver()) finishAutoplay();
        else status_->setText(QString("Autoplay: %1 pegs left.").arg(game_->board().countPegs()));
    }
    else if (activity_ == Activity::Replay && replayer_) {
        replayer_->step();
        boardWidget_->update();
        if (replayer_->hasNext())
            status_->setText(QString("Replaying: event %1 of %2.").arg(replayer_->position()).arg(replayer_->total()));
        else finishReplay();
    }
    else timer_->stop();
}

void SolitaireWindow::finishAutoplay() {
    timer_->stop();
    activity_ = Activity::Idle;
    status_->setText(game_->isGameOver() ? boardWidget_->endMessage() : "No moves are available.");
    if (game_->isGameOver()) saveRecordIfEnabled();
    refreshControls();
}

void SolitaireWindow::finishReplay() {
    timer_->stop();
    activity_ = Activity::Idle;
    status_->setText(QString("Replay finished (%1 events). Click New Game to play.").arg(replayer_->total()));
    refreshControls();                                           // replayer_ stays so the board stays up
}

void SolitaireWindow::saveRecordIfEnabled() {
    if (!recordBox_->isChecked() || replayer_ || !game_) return;
    try {
        QDir().mkpath("recordings");
        QString name = "game_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz") + ".txt";
        QString path = QDir("recordings").filePath(name);
        GameRecordIO::saveToFile(game_->record(), path.toStdString());
        status_->setText(status_->text() + "  Recording saved: " + path);
    }
    catch (const std::exception& ex) {
        status_->setText(status_->text() + "  Could not save recording: " + ex.what());
    }
}
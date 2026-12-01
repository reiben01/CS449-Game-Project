#pragma once
#include <QWidget>
#include "SolitaireGame.h"

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(SolitaireGame* game = nullptr, QWidget* parent = nullptr);
    void setGame(SolitaireGame* game);            // which game to draw (live game or a replay's game)
    void setInteractive(bool on);                 // false = clicks are ignored (automated game, replay)
    void clearSelection() { selR_ = selC_ = -1; }
    QString endMessage() const;
signals:
    void statusChanged(const QString& message);
    void gameFinished();                          // a click just ended the game
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* event) override;
private:
    int cellSize() const;
    SolitaireGame* game_;                         // not owned
    bool interactive_ = true;
    int selR_ = -1, selC_ = -1;
};
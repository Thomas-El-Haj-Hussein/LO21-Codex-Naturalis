#include "qtGameWindow.h"
#include "player.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsSimpleTextItem>
#include <QPen>
#include <QBrush>

QtView::BoardView::BoardView(Core::Game& g, std::size_t index, QWidget* parent)
    : QGraphicsView(parent), game(g), playerIndex(index), scene(new QGraphicsScene(this)){
    setScene(scene);
    refresh();
}

void QtView::BoardView::refresh(){
    scene->clear();
    Core::Player& player = game.getPlayers().at(playerIndex);

    for(const auto& entry : player.getBoard().getCards()){
        if(entry.second == nullptr){
            continue;
        }
        const double x = entry.first.x * (cardWidth - cornerWidth);
        const double y = -entry.first.y * (cardHeight - cornerHeight);
        scene->addRect(x, y, cardWidth, cardHeight, QPen(Qt::black), QBrush(Qt::white));
        QGraphicsSimpleTextItem* name = scene->addSimpleText(entry.second->getName());
        name->setPos(x + 5, y + 5);
    }
}

QtView::GameWindow::GameWindow(Core::Game& g, QWidget* parent) : QMainWindow(parent), game(g){
    setWindowTitle("Codex Naturalis");
    resize(1280, 720);

    QWidget* central = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(central);

    turnLabel = new QLabel();
    layout->addWidget(turnLabel);

    QHBoxLayout* row = new QHBoxLayout();
    scoreList = new QListWidget();
    scoreList->setMaximumWidth(200);
    row->addWidget(scoreList);

    boardTabs = new QTabWidget();
    for(std::size_t i = 0; i < game.getPlayers().size(); ++i){
        BoardView* view = new BoardView(game, i);
        boards.push_back(view);
        boardTabs->addTab(view, QString::fromStdString(game.getPlayers()[i].getName()));
    }
    row->addWidget(boardTabs);

    layout->addLayout(row);
    setCentralWidget(central);
    refresh();
}

void QtView::GameWindow::refresh(){
    turnLabel->setText(QString("Tour %1 - au tour de %2")
        .arg(game.getTurnNumber())
        .arg(QString::fromStdString(game.getCurrentPlayingPlayer().getName())));

    scoreList->clear();
    for(Core::Player& player : game.getPlayers()){
        scoreList->addItem(QString("%1 : %2 pts")
            .arg(QString::fromStdString(player.getName()))
            .arg(player.getScore()));
    }

    for(BoardView* view : boards){
        view->refresh();
    }
}
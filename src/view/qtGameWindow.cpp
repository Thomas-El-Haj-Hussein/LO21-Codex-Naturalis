#include "qtGameWindow.h"
#include "player.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsSimpleTextItem>
#include <QPen>
#include <QBrush>
#include <map>
#include <set>

namespace {
    Utils::SlotPosition facingCorner(int dx, int dy){
        if(dy > 0) return dx < 0 ? Utils::SlotPosition::TopLeft : Utils::SlotPosition::TopRight;
        return dx < 0 ? Utils::SlotPosition::BottomLeft : Utils::SlotPosition::BottomRight;
    }
}

QtView::BoardView::BoardView(Core::Game& g, std::size_t index, QWidget* parent)
    : QGraphicsView(parent), game(g), playerIndex(index), scene(new QGraphicsScene(this)){
    setScene(scene);
    refresh();
}

void QtView::BoardView::refresh(){
    scene->clear();
    Core::Player& player = game.getPlayers().at(playerIndex);

    std::map<Utils::Vector2i, Core::RessourceCard*> cards;
    for(const auto& entry : player.getBoard().getCards()){
        if(entry.second != nullptr){
            cards[entry.first] = entry.second;
        }
    }

    drawFreeSlots(cards);

    for(const auto& entry : cards){
        const double x = entry.first.x * (cardWidth - cornerWidth);
        const double y = -entry.first.y * (cardHeight - cornerHeight);
        scene->addRect(x, y, cardWidth, cardHeight, QPen(Qt::black), QBrush(Qt::white));
        QGraphicsSimpleTextItem* name = scene->addSimpleText(entry.second->getName());
        name->setPos(x + 5, y + 5);
    }
}

void QtView::BoardView::drawFreeSlots(const std::map<Utils::Vector2i, Core::RessourceCard*>& cards){
    std::set<Utils::Vector2i> freeSlots;
    if(cards.empty()){
        freeSlots.insert({0, 0});
    }

    for(const auto& entry : cards){
        for(int dx : {-1, 1}){
            for(int dy : {-1, 1}){
                Utils::Vector2i candidate{entry.first.x + dx, entry.first.y + dy};
                if(cards.count(candidate)){
                    continue;
                }
                bool free = true;
                for(int nx : {-1, 1}){
                    for(int ny : {-1, 1}){
                        auto neighbor = cards.find({candidate.x + nx, candidate.y + ny});
                        if(neighbor == cards.end()){
                            continue;
                        }
                        const auto& borders = neighbor->second->getVisibleFace().getBorders();
                        if(borders.find(facingCorner(-nx, -ny)) == borders.end()){
                            free = false;
                        }
                    }
                }
                if(free){
                    freeSlots.insert(candidate);
                }
            }
        }
    }

    QPen dashed(Qt::gray);
    dashed.setStyle(Qt::DashLine);
    for(const Utils::Vector2i& slot : freeSlots){
        const double x = slot.x * (cardWidth - cornerWidth);
        const double y = -slot.y * (cardHeight - cornerHeight);
        scene->addRect(x, y, cardWidth, cardHeight, dashed, Qt::NoBrush);
        QGraphicsSimpleTextItem* label = scene->addSimpleText(QString("(%1,%2)").arg(slot.x).arg(slot.y));
        label->setPos(x + (cardWidth - label->boundingRect().width()) / 2, y + (cardHeight - label->boundingRect().height()) / 2);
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
    const std::size_t current = currentPlayerIndex();
    std::vector<Core::Player>& players = game.getPlayers();

    turnLabel->setText(QString("Tour %1 - au tour de %2")
        .arg(game.getTurnNumber())
        .arg(QString::fromStdString(game.getCurrentPlayingPlayer().getName())));

    scoreList->clear();
    for(std::size_t i = 0; i < players.size(); ++i){
        QString name = QString::fromStdString(players[i].getName());
        if(i == current){
            name = "▶ " + name;
        }
        scoreList->addItem(QString("%1 : %2 pts").arg(name).arg(players[i].getScore()));
        boardTabs->setTabText(static_cast<int>(i), name);
    }

    for(BoardView* view : boards){
        view->refresh();
    }

        boardTabs->setCurrentIndex(static_cast<int>(current));
}

    std::size_t QtView::GameWindow::currentPlayerIndex(){
    Core::Player& current = game.getCurrentPlayingPlayer();
    std::vector<Core::Player>& players = game.getPlayers();
    for(std::size_t i = 0; i < players.size(); ++i){
        if(&players[i] == &current){
            return i;
        }
    }
    return 0;
}


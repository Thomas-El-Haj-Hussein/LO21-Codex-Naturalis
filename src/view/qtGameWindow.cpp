#include "qtGameWindow.h"
#include "player.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QScrollBar>
#include <QGraphicsSimpleTextItem>
#include <QPen>
#include <QBrush>
#include <map>
#include <set>
#include "qtViewer.h"
#include <QInputDialog>


void QtView::drawCard(QGraphicsScene* scene, const Core::Card& card, double x, double y){
    //scene->addRect(x, y, cardWidth, cardHeight, QPen(Qt::black), QBrush(Qt::white));
    QtView::CardLayout* layout = new QtView::CardLayout(card,cardWidth,cardHeight,nullptr);
    layout->setPos(x,y);
    scene->addItem(layout);
    //QGraphicsSimpleTextItem* name = scene->addSimpleText(card.getName());
    //name->setPos(x + 5, y + 5);
}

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
        drawCard(scene, *entry.second, x, y);
    }
    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-cardWidth, -cardHeight, cardWidth, cardHeight));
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


QtView::CardRowView::CardRowView(QWidget* parent) : QGraphicsView(parent), scene(new QGraphicsScene(this)){
    setScene(scene);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
    scale(0.8, 0.8);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFixedHeight((cardHeight + 50) * 0.8 + 8 + horizontalScrollBar()->sizeHint().height());
}

void QtView::CardRowView::setCards(const std::vector<const Core::Card*>& cards, const std::vector<QString>& labels){
    scene->clear();
    for(std::size_t i = 0; i < cards.size(); ++i){
        const double x = i * (cardWidth + 10);
        if(cards[i] != nullptr){
            drawCard(scene, *cards[i], x, 0);
        }
        else{
            QPen dashed(Qt::gray);
            dashed.setStyle(Qt::DashLine);
            scene->addRect(x, 0, cardWidth, cardHeight, dashed, Qt::NoBrush);
        }
        QGraphicsSimpleTextItem* label = scene->addSimpleText(labels[i]);
        label->setPos(x + (cardWidth - label->boundingRect().width()) / 2, cardHeight + 2);
    }
    scene->setSceneRect(-5, -30, cards.size() * (cardWidth + 10) + 5, cardHeight + 50);
}


QtView::GameWindow::GameWindow(Core::Game& g, QWidget* parent) : QMainWindow(parent), game(g){
    setWindowTitle("Codex Naturalis");
    resize(1280, 720);

    QWidget* central = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(central);

    turnLabel = new QLabel();
    layout->addWidget(turnLabel);


    QHBoxLayout* row = new QHBoxLayout();
    QVBoxLayout* leftLayout = new QVBoxLayout();
    leftLayout->addWidget(new QLabel("Scores"));
    scoreList = new QListWidget();
    scoreList->setMaximumHeight(120);
    scoreList->setFixedWidth(3 * (cardWidth + 10) * 0.8 + 10);
    leftLayout->addWidget(scoreList);
    leftLayout->addWidget(new QLabel("Objectifs"));
    objectivesView = new CardRowView();
    objectivesView->setFixedWidth(3 * (cardWidth + 10) * 0.8 + 10);
    leftLayout->addWidget(objectivesView);
    leftLayout->addStretch();
    row->addLayout(leftLayout);

    boardTabs = new QTabWidget();
    for(std::size_t i = 0; i < game.getPlayers().size(); ++i){
        BoardView* view = new BoardView(game, i);
        boards.push_back(view);
        boardTabs->addTab(view, QString::fromStdString(game.getPlayers()[i].getName()));
    }
    row->addWidget(boardTabs,1);
    layout->addLayout(row,1);

    QHBoxLayout* actions = new QHBoxLayout();

    QVBoxLayout* handLayout = new QVBoxLayout();
    handLayout->addWidget(new QLabel("Main"));
    handView = new CardRowView();
    handLayout->addWidget(handView);
    actions->addLayout(handLayout, 1);

    QVBoxLayout* playLayout = new QVBoxLayout();
    QHBoxLayout* cardLayout = new QHBoxLayout();
    cardBox = new QSpinBox();
    cardBox->setMinimum(1);
    cardLayout->addWidget(new QLabel("Carte n°"));
    cardLayout->addWidget(cardBox);
    playLayout->addLayout(cardLayout);
    QPushButton* flipButton = new QPushButton("Retourner");
    playLayout->addWidget(flipButton);
    QHBoxLayout* positionLayout = new QHBoxLayout();
    xBox = new QSpinBox();
    xBox->setRange(-40, 40);
    yBox = new QSpinBox();
    yBox->setRange(-40, 40);
    positionLayout->addWidget(new QLabel("x"));
    positionLayout->addWidget(xBox);
    positionLayout->addWidget(new QLabel("y"));
    positionLayout->addWidget(yBox);
    playLayout->addLayout(positionLayout);
    QPushButton* playButton = new QPushButton("Poser");
    playLayout->addWidget(playButton);
    actions->addLayout(playLayout);

    QVBoxLayout* drawLayout = new QVBoxLayout();
    QPushButton* drawRessource = new QPushButton("Piocher ressource");
    QPushButton* drawGolden = new QPushButton("Piocher dorée");
    drawLayout->addWidget(drawRessource);
    drawLayout->addWidget(drawGolden);
    actions->addLayout(drawLayout);

    QVBoxLayout* shopLayout = new QVBoxLayout();
    shopLayout->addWidget(new QLabel("Shop"));
    shopView = new CardRowView();
    shopView->setFixedWidth(4 * (cardWidth + 10) * 0.8 + 10);
    shopLayout->addWidget(shopView);
    QHBoxLayout* shopButtonsLayout = new QHBoxLayout();
    const QString shopNames[4] = {"R1", "R2", "D1", "D2"};
    for(int i = 0; i < 4; ++i){
        shopButtons[i] = new QPushButton("Prendre " + shopNames[i]);
        shopButtonsLayout->addWidget(shopButtons[i]);
    }
    shopLayout->addLayout(shopButtonsLayout);
    actions->addLayout(shopLayout);
    layout->addLayout(actions);

    QHBoxLayout* bottomLayout = new QHBoxLayout();
    messageLabel = new QLabel();
    bottomLayout->addWidget(messageLabel, 1);
    QPushButton* saveButton = new QPushButton("Sauvegarder");
    bottomLayout->addWidget(saveButton);
    layout->addLayout(bottomLayout);

    setCentralWidget(central);

    connect(flipButton, &QPushButton::clicked, this, [this](){
        Utils::Request r;
        r.type = Utils::ActionType::FlipCard;
        r.cardIndex = cardBox->value();
        send(r);
    });

    connect(playButton, &QPushButton::clicked, this, [this](){
        Utils::Request r;
        r.type = Utils::ActionType::PlayCard;
        r.cardIndex = cardBox->value();
        r.position = {xBox->value(), yBox->value()};
        send(r);
    });

    connect(drawRessource, &QPushButton::clicked, this, [this](){
        Utils::Request r;
        r.type = Utils::ActionType::DrawCard;
        r.drawFrom = Utils::CardType::Ressource;
        r.drawSlot = 0;
        send(r);
    });

    connect(drawGolden, &QPushButton::clicked, this, [this](){
        Utils::Request r;
        r.type = Utils::ActionType::DrawCard;
        r.drawFrom = Utils::CardType::Golden;
        r.drawSlot = 0;
        send(r);
    });

    connect(saveButton, &QPushButton::clicked, this, [this](){
        bool ok = false;
        const QString name = QInputDialog::getText(this, "Sauvegarder", "Nom de la sauvegarde :", QLineEdit::Normal, QString(), &ok).trimmed();
        if(!ok || name.isEmpty()){
            return;
        }
        Utils::Request r;
        r.type = Utils::ActionType::Save;
        r.saveLocation = name.toStdString();
        send(r);
    });

    for(int i = 0; i < 4; ++i){
        connect(shopButtons[i], &QPushButton::clicked, this, [this, i](){
            Utils::Request r;
            r.type = Utils::ActionType::DrawCard;
            r.drawFrom = i < 2 ? Utils::CardType::Ressource : Utils::CardType::Golden;
            r.drawSlot = i % 2 + 1;
            send(r);
        });
    }

    refresh();
}

void QtView::GameWindow::setController(Control::Controller* c){
    controller = c;
    refresh(); //affichait pas la main directement avant
}

void QtView::GameWindow::send(const Utils::Request& r){
    if(controller == nullptr){
        return;
    }
    messageLabel->clear();
    controller->inform(r);
    refresh();
}


void QtView::GameWindow::save(){
    bool ok = false;
    QString name = QInputDialog::getText(this, "Sauvegarder", "Nom de la sauvegarde :", QLineEdit::Normal, "", &ok).trimmed();
    if(!ok || name.isEmpty()){
        return;
    }
    Utils::Request r;
    r.type = Utils::ActionType::Save;
    r.saveLocation = name.toStdString();
    send(r);
    messageLabel->setText("Partie sauvegardée sous le nom " + name);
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
    std::vector<const Core::Card*> objectives;
    std::vector<QString> objectiveLabels;
    for(const Core::ObjectiveCard* objective : game.getCommonObjectives()){
        objectives.push_back(objective);
        objectiveLabels.push_back("Commun");
    }
    if(players[current].hasSecretObjective()){
        objectives.push_back(&players[current].getSecretObjective());
        objectiveLabels.push_back("Secret");
    }
    objectivesView->setCards(objectives, objectiveLabels);

    std::vector<const Core::Card*> hand;
    std::vector<QString> handLabels;
    for(const Core::Card* card : players[current].getHand()){
        hand.push_back(card);
        handLabels.push_back(QString::number(hand.size()));
    }
    handView->setCards(hand, handLabels);
    cardBox->setMaximum(hand.empty() ? 1 : static_cast<int>(hand.size()));

    std::vector<const Core::Card*> shop = {
        game.getVisibleRessourceCard(0),
        game.getVisibleRessourceCard(1),
        game.getVisibleGoldenCard(0),
        game.getVisibleGoldenCard(1)
    };
    shopView->setCards(shop, {"R1", "R2", "D1", "D2"});
    for(int i = 0; i < 4; ++i){
        shopButtons[i]->setEnabled(shop[i] != nullptr);
    }
}

void QtView::GameWindow::printMessage(const std::string& msg){
    messageLabel->setText(QString::fromStdString(msg));
}

void QtView::GameWindow::clearScreen(){}
void QtView::GameWindow::printHelp(){}
void QtView::GameWindow::printHand(const Core::Player&){}
void QtView::GameWindow::printBoard(const Core::Player&, const Utils::Vector2i*){}
void QtView::GameWindow::showScore(const Core::Player&){}
void QtView::GameWindow::printMarket(const Core::RessourceCard*, const Core::RessourceCard*, const Core::GoldenCard*, const Core::GoldenCard*){}
void QtView::GameWindow::printCommonObjectives(const Core::ObjectiveCard*, const Core::ObjectiveCard*, const std::string&, const std::string&, const std::string&){}
void QtView::GameWindow::printSecretObjective(const Core::ObjectiveCard&){}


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
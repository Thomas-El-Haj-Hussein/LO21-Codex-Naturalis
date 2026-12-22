#pragma once
#include "game.h"
#include "viewer.h"
#include "controller.h"
#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTabWidget>
#include <QListWidget>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>
#include <cstddef>
#include <vector>
#include <map>


namespace QtView {

    constexpr int cardWidth = 120;
    constexpr int cardHeight = 80;
    constexpr int cornerWidth = 30;
    constexpr int cornerHeight = 24;

    void drawCard(QGraphicsScene* scene, const Core::Card& card, double x, double y);


    class BoardView : public QGraphicsView {
        private:
            Core::Game& game;
            std::size_t playerIndex;
            QGraphicsScene* scene;
            void drawFreeSlots(const std::map<Utils::Vector2i, Core::RessourceCard*>& cards);
        public:
            BoardView(Core::Game& g, std::size_t index, QWidget* parent = nullptr);
            void refresh();
    };

    class CardRowView : public QGraphicsView {
        private:
            QGraphicsScene* scene;
        public:
            explicit CardRowView(QWidget* parent = nullptr);
            void setCards(const std::vector<const Core::Card*>& cards, const std::vector<QString>& labels);
    };

    class GameWindow : public QMainWindow, public View::Viewer {
        private:
            Core::Game& game;
            QLabel* turnLabel;
            QListWidget* scoreList;
            QTabWidget* boardTabs;
            std::vector<BoardView*> boards;
            std::size_t currentPlayerIndex();
            //gamewindow est cree et apres controller, donc une fois que controller existe,
            //on lui donne gamewindow comme viewer
            //et on donne a gamewindow ladresse du controller
            Control::Controller* controller = nullptr; 
            CardRowView* objectivesView;
            QLabel* messageLabel; //affiche les messages du controller
            QListWidget* handList; //cartes main
            QSpinBox* xBox; //champs pour poser
            QSpinBox* yBox;
            QPushButton* shopButtons[4];
            void send(const Utils::Request& r);
            void save();
            CardRowView* handView;
            CardRowView* shopView;
            QSpinBox* cardBox;


        public: //memes methodes que Viewer
            explicit GameWindow(Core::Game& g, QWidget* parent = nullptr);
            void setController(Control::Controller* c);
            void refresh();

            void printMessage(const std::string& msg) override;
            void clearScreen() override;
            void printHelp() override;
            void printHand(const Core::Player& player) override;
            void printBoard(const Core::Player& player, const Utils::Vector2i* center = nullptr) override;
            void showScore(const Core::Player& player) override;
            void printMarket(
                const Core::RessourceCard* resource1,
                const Core::RessourceCard* resource2,
                const Core::GoldenCard* golden1,
                const Core::GoldenCard* golden2
            ) override;
            void printCommonObjectives(
                const Core::ObjectiveCard* objective1,
                const Core::ObjectiveCard* objective2,
                const std::string& heading = "OBJECTIFS COMMUNS",
                const std::string& label1 = "Objectif 1",
                const std::string& label2 = "Objectif 2"
            ) override;
            void printSecretObjective(const Core::ObjectiveCard& objective) override;
    };
}
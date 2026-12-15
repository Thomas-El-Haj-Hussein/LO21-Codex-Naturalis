#pragma once
#include "game.h"
#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTabWidget>
#include <QListWidget>
#include <QLabel>
#include <cstddef>
#include <vector>
#include <map>


namespace QtView {

    class BoardView : public QGraphicsView {
        private:
            Core::Game& game;
            std::size_t playerIndex;
            QGraphicsScene* scene;
            void drawFreeSlots(const std::map<Utils::Vector2i, Core::RessourceCard*>& cards);
        public:
            static constexpr int cardWidth = 120;
            static constexpr int cardHeight = 80;
            static constexpr int cornerWidth = 30;
            static constexpr int cornerHeight = 24;

            BoardView(Core::Game& g, std::size_t index, QWidget* parent = nullptr);
            void refresh();
    };

    class GameWindow : public QMainWindow {
        private:
            Core::Game& game;
            QLabel* turnLabel;
            QListWidget* scoreList;
            QTabWidget* boardTabs;
            std::vector<BoardView*> boards;
            std::size_t currentPlayerIndex();
        public:
            explicit GameWindow(Core::Game& g, QWidget* parent = nullptr);
            void refresh();
    };
}
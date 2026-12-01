#pragma once
#include "player.h"
#include "game.h"

namespace Control {

    using namespace Core;

    class Controller{
        private:
            Game game;
            Player* currentPlayer;
        public:
            Controller();
    };
}
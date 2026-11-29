#pragma once
#include "game.h"

namespace Controller {

    class GameController {
    public:
        explicit GameController(Core::Game& game);

    private:
        Core::Game& game;
    };
}

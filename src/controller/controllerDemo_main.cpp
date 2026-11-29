#include "gameController.h"
#include <iostream>

// Lance une partie et démontre le cycle pose, pioche et changement de joueur.
int main() {
    Core::Game game;
    Controller::GameController controller(game, {"Ada", "Lin"});
    const Controller::ActionResult start = controller.startGame();
    if(!start.success){
        std::cerr << start.message << "\n";
        return 1;
    }

    std::cout << "Joueur courant : "
              << controller.getCurrentPlayer().getName() << "\n";

    Controller::ActionResult play =
        controller.playCard(0, {0, 0}, 0);
    std::cout << play.message << "\n";

    if(play.success){
        Controller::ActionResult draw =
            controller.drawCard(Core::DrawSource::ResourceVisible0);
        std::cout << draw.message << "\n";
        std::cout << "Joueur courant : "
                  << controller.getCurrentPlayer().getName() << "\n";
    }

    return play.success ? 0 : 1;
}

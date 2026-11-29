#include "gameController.h"
#include <iostream>
#include <map>

namespace {

    // Ajoute quatre coins visibles pour préparer les scénarios géométriques.
    void addAllCorners(Core::Face& face) {
        face.AddSlot(Utils::SlotPosition::TopLeft, Utils::Ressource::Insecte);
        face.AddSlot(Utils::SlotPosition::TopRight, Utils::Ressource::Animal);
        face.AddSlot(Utils::SlotPosition::BottomLeft, Utils::Ressource::Vegetal);
        face.AddSlot(Utils::SlotPosition::BottomRight, Utils::Ressource::Champignon);
    }

    // Vérifie la correspondance des coins pour une direction diagonale.
    bool testDirection(Utils::Vector2i target,
                       Utils::SlotPosition existingCorner,
                       Utils::SlotPosition newCorner) {
        Core::Face existingFace(0);
        addAllCorners(existingFace);
        Core::RessourceCard existing("Existing", Utils::Domaine::Animal,
                                     existingFace);

        Core::Face newFace(0);
        addAllCorners(newFace);
        Core::RessourceCard candidate("Candidate", Utils::Domaine::Animal,
                                      newFace);

        Core::Board board;
        board.addCard({0, 0}, existing);
        if(!board.canPlace(candidate, target, 0)){
            return false;
        }
        board.placeCard(candidate, target, 0);

        const Core::RessourceCard* placedNeighbour = board.getCard({0, 0});
        const Core::RessourceCard* placedCard = board.getCard(target);
        if(placedNeighbour == nullptr || placedCard == nullptr ||
           board.getCards().size() != 2){
            return false;
        }
        if(placedNeighbour->getVisibleFace().isBorderVisible(existingCorner) ||
           !placedCard->getVisibleFace().isBorderVisible(newCorner)){
            return false;
        }

        const Utils::SlotPosition corners[] = {
            Utils::SlotPosition::TopLeft,
            Utils::SlotPosition::TopRight,
            Utils::SlotPosition::BottomLeft,
            Utils::SlotPosition::BottomRight
        };
        for(Utils::SlotPosition corner : corners){
            if(corner != existingCorner &&
               !placedNeighbour->getVisibleFace().isBorderVisible(corner)){
                return false;
            }
        }
        return true;
    }

    // Vérifie que les placements refusés ne changent pas le plateau.
    bool testRefusedPlacementsDoNotMutateBoard() {
        Core::Face existingFace(0);
        addAllCorners(existingFace);
        Core::RessourceCard existing("Existing", Utils::Domaine::Animal,
                                     existingFace);
        Core::Face candidateFace(0);
        addAllCorners(candidateFace);
        Core::RessourceCard candidate("Candidate", Utils::Domaine::Animal,
                                      candidateFace);
        Core::Board board;
        board.addCard({0, 0}, existing);

        Core::RessourceCard* placedExisting = board.getCard({0, 0});
        placedExisting->getVisibleFaceMutable().markBorderCovered(
            Utils::SlotPosition::TopLeft);
        if(board.canPlace(candidate, {-1, 1}, 0) ||
           board.placeCard(candidate, {-1, 1}, 0) != 0 ||
           board.doesCardExist({-1, 1}) || board.getCards().size() != 1 ||
           placedExisting->getVisibleFace().isBorderVisible(
               Utils::SlotPosition::TopLeft)){
            return false;
        }

        Core::Face noContactFace(0);
        noContactFace.AddSlot(Utils::SlotPosition::TopRight,
                              Utils::Ressource::Animal);
        Core::RessourceCard noContact("NoContact", Utils::Domaine::Animal,
                                      noContactFace);
        Core::Board noContactBoard;
        noContactBoard.addCard({0, 0}, noContact);
        if(noContactBoard.canPlace(candidate, {-1, 1}, 0) ||
           noContactBoard.placeCard(candidate, {-1, 1}, 0) != 0 ||
           noContactBoard.doesCardExist({-1, 1}) ||
           noContactBoard.getCards().size() != 1){
            return false;
        }

        if(noContactBoard.canPlace(candidate, {5, 5}, 0) ||
           noContactBoard.placeCard(candidate, {5, 5}, 0) != 0 ||
           noContactBoard.doesCardExist({5, 5}) ||
           noContactBoard.getCards().size() != 1){
            return false;
        }
        return true;
    }

    // Vérifie qu'une pose peut recouvrir un coin sur plusieurs cartes distinctes.
    bool testMultipleDistinctNeighbours() {
        Core::Face candidateFace(1);
        addAllCorners(candidateFace);
        Core::RessourceCard candidate("Candidate", Utils::Domaine::Animal,
                                      candidateFace);
        Core::Board board;

        struct Neighbour {
            Utils::Vector2i position;
            Utils::SlotPosition corner;
        };
        const Neighbour neighbours[] = {
            {{-1, -1}, Utils::SlotPosition::TopRight},
            {{-1,  1}, Utils::SlotPosition::BottomRight},
            {{ 1, -1}, Utils::SlotPosition::TopLeft},
            {{ 1,  1}, Utils::SlotPosition::BottomLeft}
        };
        Core::RessourceCard existing[4];
        for(unsigned int i = 0; i < 4; ++i){
            Core::Face face(0);
            addAllCorners(face);
            existing[i] = Core::RessourceCard("Neighbour",
                                              Utils::Domaine::Animal, face);
            board.addCard(neighbours[i].position, existing[i]);
        }

        if(!board.canPlace(candidate, {0, 0}, 0) ||
           board.placeCard(candidate, {0, 0}, 0) == 0 ||
           board.getCards().size() != 5){
            return false;
        }
        for(const Neighbour& neighbour : neighbours){
            const Core::RessourceCard* card = board.getCard(neighbour.position);
            if(card == nullptr ||
               card->getVisibleFace().isBorderVisible(neighbour.corner)){
                return false;
            }
        }
        return true;
    }

    // Vérifie le refus de deux contacts attribués à une même carte.
    bool testMultipleCornersFromSameCardAreRejected() {
        Core::Face existingFace(0);
        addAllCorners(existingFace);
        Core::RessourceCard existingA("ExistingA", Utils::Domaine::Animal,
                                      existingFace);
        Core::RessourceCard existingB("ExistingB", Utils::Domaine::Animal,
                                      existingFace);
        Core::Face candidateFace(1);
        addAllCorners(candidateFace);
        Core::RessourceCard candidate("Candidate", Utils::Domaine::Animal,
                                      candidateFace);

        Core::Board board;
        board.addCard({-1, -1}, existingA);
        board.addCard({-1, 1}, existingB);

        // Le modèle associe normalement un contact à chaque position.
        // L'alias temporaire exerce la protection contre les doublons.
        auto& cards = const_cast<std::map<Utils::Vector2i, Core::RessourceCard*>&>(
            board.getCards());
        Core::RessourceCard* first = cards.at({-1, -1});
        Core::RessourceCard* second = cards.at({-1, 1});
        cards[{ -1, 1 }] = first;
        const bool rejected = !board.canPlace(candidate, {0, 0}, 0) &&
                              board.placeCard(candidate, {0, 0}, 0) == 0 &&
                              !board.doesCardExist({0, 0}) &&
                              board.getCards().size() == 2;
        cards[{ -1, 1 }] = second;
        return rejected;
    }
}

// Lance les tests géométriques et le cycle de jeu contrôlé.
int main() {
    if(!testDirection({-1, 1}, Utils::SlotPosition::TopLeft,
                      Utils::SlotPosition::BottomRight) ||
       !testDirection({-1, -1}, Utils::SlotPosition::BottomLeft,
                      Utils::SlotPosition::TopRight) ||
       !testDirection({1, 1}, Utils::SlotPosition::TopRight,
                      Utils::SlotPosition::BottomLeft) ||
       !testDirection({1, -1}, Utils::SlotPosition::BottomRight,
                      Utils::SlotPosition::TopLeft)){
        std::cerr << "Placement geometry direction test failed\n";
        return 20;
    }
    if(!testRefusedPlacementsDoNotMutateBoard()){
        std::cerr << "Rejected placement mutated the board or was accepted\n";
        return 21;
    }
    if(!testMultipleDistinctNeighbours()){
        std::cerr << "Multiple-neighbour placement test failed\n";
        return 22;
    }
    if(!testMultipleCornersFromSameCardAreRejected()){
        std::cerr << "Multiple corners from one card were not rejected\n";
        return 23;
    }

    Core::Game existingGame;
    existingGame.startGame({"Existing"});
    Controller::GameController attachedController(existingGame, {"Ignored"});
    if(attachedController.startGame().success ||
       attachedController.getCurrentPlayer().getName() != "Existing"){
        return 35;
    }

    Core::Game game;
    Controller::GameController controller(game, {"Ada", "Lin"});

    if(!controller.getPlayers().empty()){
        return 24;
    }
    if(controller.playCard(0, {0, 0}, 0).success ||
       controller.drawCard(Core::DrawSource::ResourceVisible0).success){
        return 25;
    }

    const Controller::ActionResult start = controller.startGame();
    if(!start.success || start.message.empty()){
        return 26;
    }
    if(controller.startGame().success || controller.getPlayers().size() != 2){
        return 27;
    }
    if(controller.getCurrentPlayer().getName() != "Ada"){
        return 1;
    }
    if(controller.getPlayers()[1] != "Lin" ||
       controller.getCurrentHand().size() != 3 ||
       controller.getHand("Ada").size() != 3){
        return 2;
    }
    if(!controller.getCurrentBoard().empty() ||
       controller.getCurrentScore() != 0 ||
       controller.getCurrentPlayerIndex() != 0){
        return 28;
    }

    const Controller::MarketView market = controller.getMarket();
    for(unsigned int index = 0; index < 2; ++index){
        if(market.resources[index] == nullptr ||
           market.goldens[index] == nullptr){
            return 29;
        }
    }
    const auto earlyDraw =
        controller.drawCard(Core::DrawSource::ResourceVisible0);
    if(earlyDraw.success ||
       controller.getPhase() != Core::GamePhase::WaitingForCard ||
       controller.getCurrentPlayerIndex() != 0){
        return 34;
    }

    auto invalid = controller.playCard(0, {1, 1}, 0);
    if(invalid.success || invalid.message.empty()){
        return 3;
    }
    auto invalidFace = controller.playCard(0, {0, 0}, 2);
    if(invalidFace.success){
        return 10;
    }

    auto first = controller.playCard(0, {0, 0}, 0);
    if(!first.success){
        return 4;
    }
    if(controller.getPhase() != Core::GamePhase::WaitingForDraw ||
       controller.getCurrentPlayer().getName() != "Ada" ||
       controller.getCurrentBoard().size() != 1 ||
       controller.getCurrentHand().size() != 2){
        return 5;
    }

    auto doublePlay = controller.playCard(0, {1, 1}, 0);
    if(doublePlay.success){
        return 6;
    }

    auto emptyPileDraw = controller.drawCard(Core::DrawSource::ResourcePile);
    if(emptyPileDraw.success ||
       controller.getPhase() != Core::GamePhase::WaitingForDraw ||
       controller.getCurrentPlayer().getName() != "Ada"){
        return 30;
    }

    auto draw = controller.drawCard(Core::DrawSource::ResourceVisible0);
    if(!draw.success){
        return 7;
    }
    if(controller.getCurrentPlayer().getName() != "Lin"){
        return 8;
    }
    if(controller.getPhase() != Core::GamePhase::WaitingForCard){
        return 9;
    }
    if(controller.getCurrentPlayerIndex() != 1 ||
       controller.getCurrentHand().size() != 3){
        return 31;
    }
    if(controller.getMarket().resources[1] != nullptr){
        return 33;
    }

    std::cout << "Controller cycle test: OK\n";
    return 0;
}

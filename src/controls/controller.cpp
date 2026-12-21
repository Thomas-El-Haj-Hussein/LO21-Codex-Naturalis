#include "controller.h"
#include <array>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include "json.h"
#include "consoleViewer.h"

bool Control::ConcretePlacementStarter::canPlace(const Card& card, Player& player, const Vector2i& position) const {
    // Position non valide
    if(position.x != 0 && position.y !=0){
        return false;
    }

    if(player.getBoard().doesCardExist({0,0})){
        return false;
    }

    const RessourceCard* _c = dynamic_cast<const RessourceCard*>(&card);
    if(!_c){
        return false;
    }
    else if(!_c->isStarter())
    {
        return false;
    }
    else{
        return true;
    }
}

bool Control::ConcretePlacementNeighbor::hasNeightboor(Board& board, const Vector2i position) const{
    int count = 0;
    if(board.doesCardExist({position.x + 1, position.y + 1})){
        count++;
    }
    if(board.doesCardExist({position.x - 1, position.y - 1})){
        count++;
    }
    if(board.doesCardExist({position.x + 1, position.y - 1})){
        count++;
    }
    if(board.doesCardExist({position.x - 1, position.y + 1})){
        count++;
    }

    return (bool)count;
}

bool Control::ConcretePlacementNeighbor::isNeighboorBorderFree(Board& board, const Vector2i& position, const Vector2i& move, Utils::SlotPosition sp) const {
    if(board.doesCardExist({position.x + move.x, position.y + move.y})){
        RessourceCard& _r = dynamic_cast<RessourceCard&>(board.getCard({position.x + move.x, position.y + move.y}));
        if(_r.getVisibleFace().hasFreeBorder(sp)){
            return true;
        }
        else{
            return false;
        }
    }
    else{
        return true;
    }
}

bool Control::ConcretePlacementNeighbor::canPlace(const Card& card, Player& player, const Vector2i& position) const {
    // Une carte est déjà sur cet emplacement
    if(player.getBoard().doesCardExist(position)){
        return false;
    }

    return hasNeightboor(player.getBoard(),position)
    && isNeighboorBorderFree(player.getBoard(),position,{1,1},Utils::SlotPosition::BottomLeft) 
    && isNeighboorBorderFree(player.getBoard(),position,{-1,-1},Utils::SlotPosition::TopRight)
    && isNeighboorBorderFree(player.getBoard(),position,{1,-1},Utils::SlotPosition::TopLeft)
    && isNeighboorBorderFree(player.getBoard(),position,{-1,1},Utils::SlotPosition::BottomRight);
}

bool Control::ConcretePlacementAI::canPlace(const Card& card, Player& player, const Vector2i& position) const {
    if(player.getBoard().doesCardExist(position)){
        return false;
    }
    return true;
}

Control::Controller::Controller(Core::Game& game)
    : game(game){
}

void Control::Controller::initalSetupHook(){
    Pile& basePile = game.getPile(CardType::Base);
    Pile& ressourcePile = game.getPile(CardType::Ressource);
    Pile& goldenPile = game.getPile(CardType::Golden);
    Pile& objectivePile = game.getPile(CardType::Goal);
    
    for(auto it = game.getPlayers().begin(); it != game.getPlayers().end(); it++){
        (*it).drawCardFromPile(basePile);
        (*it).drawCardFromPile(ressourcePile);
        (*it).drawCardFromPile(ressourcePile);
        (*it).drawCardFromPile(goldenPile);

        (*it).drawCardFromPile(objectivePile);
        (*it).drawCardFromPile(objectivePile);
    }
}

void Control::Controller::setupGame(){
    Pile& basePile = game.getPile(CardType::Base);
    Pile& ressourcePile = game.getPile(CardType::Ressource);
    Pile& goldenPile = game.getPile(CardType::Golden);
    Pile& objectivePile = game.getPile(CardType::Goal);

    basePile.shuffle();
    goldenPile.shuffle();
    ressourcePile.shuffle();
    objectivePile.shuffle();

    ObjectiveCard* objCommon1 = dynamic_cast<ObjectiveCard*>((objectivePile.PickCard().release()));
    ObjectiveCard* objCommon2 = dynamic_cast<ObjectiveCard*>((objectivePile.PickCard().release()));

    game.setCommonObjective(1,objCommon1);
    game.setCommonObjective(2,objCommon2);

    initalSetupHook();
}

bool Control::Controller::canPlaceCard(const Core::Card& card, Core::Player& player){
    const ObjectiveCard* oc = dynamic_cast<const Core::ObjectiveCard*>(&card);
    if(oc){
        if(!player.hasSecretObjective()){
            return true;
        }
    }
    return false;
}

bool Control::Controller::canPlaceCard(const Core::Card& card, Core::Player& player, const Utils::Vector2i& position, const StrategyPlacement& strategy){
    const RessourceCard* rc = dynamic_cast<const Core::RessourceCard*>(&card);
    if(rc){
        return strategy.canPlace(card,player,position);
    }
    else
    {
        return false;
    }
    
}

void Control::Controller::playHook(Request r){
    View::ConsoleViewer& viewer = View::ConsoleViewer::getInstance();

    Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

            if(r.cardIndex <= 0 || static_cast<unsigned int>(r.cardIndex) > currentPlayer.getHandCount()){
                viewer.printMessage("[JEU] : Vous ne possedez pas cette carte");
                return;
            }

            Core::Card* selectedCard = currentPlayer.getCardAtIndex(static_cast<unsigned int>(r.cardIndex));

            if(currentPlayer.getPhase() == Utils::Phase::ChoseObjectif){
                if(canPlaceCard(*selectedCard,currentPlayer)){
                    auto* objectiveCard = dynamic_cast<Core::ObjectiveCard*>(selectedCard);
                    placeCard(*objectiveCard, currentPlayer);
                    const std::vector<Core::Card*> hand = currentPlayer.getHand();
                    for(const Core::Card* card : hand){
                        if(dynamic_cast<const Core::ObjectiveCard*>(card)){
                            currentPlayer.removeCardFromHand(card->getName().toStdString());
                        }
                    }
                    currentPlayer.switchPhase(Utils::Phase::ChoseStarter);
                }
                else{
                    viewer.printMessage("[OBJECTIF] : Vous devez poser votre objectif");
                    return;
                }
            }
            else if(currentPlayer.getPhase() == Utils::Phase::ChoseStarter){
                if(canPlaceCard(*selectedCard,currentPlayer,r.position,ConcretePlacementStarter())){
                    auto* ressourceCard = dynamic_cast<Core::RessourceCard*>(selectedCard);
                    const unsigned int score = ressourceCard->getVisibleFace().getScore(currentPlayer.getBoard());
                    if(placeCard(*ressourceCard, currentPlayer, r.position)){
                        currentPlayer.addScore(score);
                    }
                    currentPlayer.switchPhase(Utils::Phase::Playing);
                }
                else{
                    viewer.printMessage("[STARTER] : Vous devez poser votre starter en 0 0");
                    return;
                }
            }
            else if(currentPlayer.getPhase() == Utils::Phase::Playing){
                if(canPlaceCard(*selectedCard,currentPlayer,r.position,ConcretePlacementNeighbor())){
                    auto* ressourceCard = dynamic_cast<Core::RessourceCard*>(selectedCard);
                    if(ressourceCard->getVisibleFace().isPlayable(currentPlayer.getBoard())){
                        const unsigned int score = ressourceCard->getVisibleFace().getScore(currentPlayer.getBoard());
                        if(placeCard(*ressourceCard, currentPlayer, r.position)){
                            currentPlayer.addScore(score);
                            currentPlayer.switchPhase(Utils::Phase::Drawing);
                        }
                    }
                    else{
                        viewer.printMessage("[JEU] : Vous n'avez pas les ressources nécessaires");
                        return;
                    }
                }
                else{
                    viewer.printMessage("[JEU] : Placement non valide");
                    return;
                }
            }
            else if(currentPlayer.getPhase() == Utils::Phase::Drawing){
                viewer.printMessage("[JEU] : Vous devez piocher, tapez 'aide'");
                return;
            }
    return;
}

void Control::Controller::drawHook(Request r){
    View::ConsoleViewer& viewer = View::ConsoleViewer::getInstance();
    if (game.getCurrentPlayingPlayer().getPhase() != Phase::Drawing) {
                viewer.printMessage("[JEU] : Vous devez poser une carte avant de piocher.");
                return;
            }

            bool drawSucceeded = false;

            if (r.drawSlot == 0) {
                // Pioche directement depuis la pile.
                drawSucceeded = game.getCurrentPlayingPlayer()
                    .drawCardFromPile(game.getPile(r.drawFrom));
            }
            else if (r.drawSlot >= 1 && r.drawSlot <= 2
                    && r.drawFrom == Utils::CardType::Ressource) {
                // Prendre une carte Ressource du marché.
                drawSucceeded = game.takeMarketRessourceCard(
                    static_cast<std::size_t>(r.drawSlot - 1)
                );
            }
            else if (r.drawSlot >= 1 && r.drawSlot <= 2
                    && r.drawFrom == Utils::CardType::Golden) {
                // Prendre une carte Dorée du marché.
                drawSucceeded = game.takeMarketGoldenCard(
                    static_cast<std::size_t>(r.drawSlot - 1)
                );
            }

            if (drawSucceeded) {

                viewer.clearScreen();

                game.getCurrentPlayingPlayer().switchPhase(Phase::Playing);
                game.nextTurn();

            }
            else {
                viewer.printMessage("La pioche a échoué. Réessayez.");
            }

    return;
}

void Control::ControllerWithAI::initalSetupHook() {
    Pile& basePile = game.getPile(CardType::Base);
    Pile& ressourcePile = game.getPile(CardType::Ressource);
    Pile& goldenPile = game.getPile(CardType::Golden);
    Pile& objectivePile = game.getPile(CardType::Goal);

    for(auto it = game.getPlayers().begin(); it != game.getPlayers().end(); it++){
        if ((*it).isAI()){
            Core::RessourceCard ressource1 = Core::RessourceCard::createBlankCard(Utils::Ressource::Champignon, "ressource1");
            ressource1.Flip();
            (*it).addCardToHand(ressource1);
            Core::RessourceCard ressource2 = Core::RessourceCard::createBlankCard(Utils::Ressource::Animal, "ressource2");
            ressource2.Flip();
            (*it).addCardToHand(ressource2);
            Core::RessourceCard ressource3 = Core::RessourceCard::createBlankCard(Utils::Ressource::Insecte, "ressource3");
            ressource3.Flip();
            (*it).addCardToHand(ressource3);
            Core::RessourceCard ressource4 = Core::RessourceCard::createBlankCard(Utils::Ressource::Vegetal, "ressource4");
            ressource4.Flip();
            (*it).addCardToHand(ressource4);
            (*it).playCardToBoard(ressource1, {0, 0});
            (*it).playCardToBoard(ressource2, {1, 0});
            (*it).playCardToBoard(ressource3, {2, 0});
            (*it).playCardToBoard(ressource4, {3, 0});
        }
        else{
        (*it).drawCardFromPile(basePile);
        (*it).drawCardFromPile(ressourcePile);
        (*it).drawCardFromPile(ressourcePile);
        (*it).drawCardFromPile(goldenPile);

        (*it).drawCardFromPile(objectivePile);
        (*it).drawCardFromPile(objectivePile);
        }
    }
}

void Control::ControllerWithAI::playHook(Request r) {
    if (game.getCurrentPlayingPlayer().isAI()){}
    /*    à vérifier pour les 2 colonnes

    * possède ressources demandées par la carte dorure
        OUI : défausser carte dorure
              ajouterles points de la carte
              remplacer la carte prise
        NON : passer
    * carte dorure rapporte 5 points ou correspond à un des deux objectifs communs

        correspond à objectif si
            * possède les objets indiqués
            * couleur majoritaire de l'objectif

        OUI : prendre carte
              retourner carte
              ajouter aux ressources dans la colonne correspondant à sa couleur
              remplacer la carte prise
        NON : passer
    * else
              prendre carte ressource
              retourner carte ressource
              aujouter aux ressources dans la colonne correspondant à sa couleur
              remplacer la carte prise  */
    else
        Controller::playHook(r);
}
void Control::ControllerWithAI::drawHook(Request r) {
    /* pioche deux cartes dans le shop
    une de la colonne de gauche et une de la colonne de droite*/
}


void Control::Controller::inform(Request r){
    View::ConsoleViewer& viewer = View::ConsoleViewer::getInstance();

    Core::RessourceCard* _c = nullptr;

    switch(r.type){
        case Control::ActionType::Help:
            viewer.clearScreen();
            viewer.printHelp();
            break;

        case Control::ActionType::Save:
                Json::JsonHandler::getInstance()->WriteGame(game,r.saveLocation);
                break;

        case Control::ActionType::ShowHand: {
                vector<Card*> hand = game.getCurrentPlayingPlayer().getHand();
                viewer.clearScreen();
                viewer.printHand(game.getCurrentPlayingPlayer());
                break;
            }
        case Control::ActionType::ShowShop: {
            viewer.clearScreen();

            viewer.printMarket(
                game.getVisibleRessourceCard(0),
                game.getVisibleRessourceCard(1),
                game.getVisibleGoldenCard(0),
                game.getVisibleGoldenCard(1)
            );

            viewer.printCommonObjectives(game.getCommonObjectives()[0], game.getCommonObjectives()[1]);
            if(game.getCurrentPlayingPlayer().hasSecretObjective()){
                viewer.printSecretObjective(game.getCurrentPlayingPlayer().getSecretObjective());
            }

            break;
        }
        case Control::ActionType::ShowBoard: {
            viewer.clearScreen();

            try {
                Core::Player& player = r.targetPlayer.empty()
                    ? game.getCurrentPlayingPlayer()
                    : game.getPlayer(r.targetPlayer);

                viewer.printBoard(player, r.hasPosition ? &r.position : nullptr);
            }
            catch (const char* error) {
                viewer.printMessage(error); // À adapter selon les méthodes du Viewer
            }
            break;
        }
        case Control::ActionType::ShowScore:
            viewer.showScore(game.getCurrentPlayingPlayer());
            break;

        case Control::ActionType::Quit:
            exit(0);
            break;

        case Control::ActionType::Invalid:
            viewer.printMessage(r.error);
            break;

        case Control::ActionType::PlayCard: {
            
            playHook(r);

            break;
        }
        case Control::ActionType::FlipCard: {
            Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

            if(r.cardIndex <= 0
                || static_cast<unsigned int>(r.cardIndex) > currentPlayer.getHandCount()){
                viewer.printMessage("Index de carte invalide.");
                break;
            }

            _c = dynamic_cast<Core::RessourceCard*>(
                currentPlayer.getCardAtIndex(static_cast<unsigned int>(r.cardIndex)));

            if(_c){
                _c->Flip();
                viewer.clearScreen();
                viewer.printHand(currentPlayer);
            }
            else{
                viewer.printMessage("[ERREUR] : Cette carte ne peut pas être retournée.");
            }

            break;
        }

        case Control::ActionType::DrawCard: {

            drawHook(r);

            break;
        }
    }
}

bool Control::Controller::placeCard(RessourceCard& card, Player& player, const Utils::Vector2i& position){
    Player& currentPlayer = game.getCurrentPlayingPlayer();
    if(&currentPlayer != &player){
        return false;
    }

    if(currentPlayer.getPhase() == Phase::ChoseStarter){
        return canPlaceCard(card, player, position, ConcretePlacementStarter()) && player.playCardToBoard(card, position);
    }
    if(currentPlayer.getPhase() == Phase::Playing){
        return canPlaceCard(card, player, position, ConcretePlacementNeighbor()) && player.playCardToBoard(card, position);
    }
    return false;
}

bool Control::Controller::placeCard(const ObjectiveCard& card, Player& player){
    if(&game.getCurrentPlayingPlayer() != &player || !canPlaceCard(card, player)){
        return false;
    }


    const std::string cardName = card.getName().toStdString();
    std::unique_ptr<ObjectiveCard> secret(card.clone());
    if(!player.removeCardFromHand(cardName)){
        return false;
    }

    player.setSecretObjective(*secret.release());
    return true;
}

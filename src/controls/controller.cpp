#include "controller.h"
#include <array>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include "json.h"
#include "input.h"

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

Control::Controller::Controller(Core::Game& game, View::Viewer& viewer)
    : game(game), viewer(viewer){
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
                    if(placeCard(*ressourceCard, currentPlayer, r.position)){
                        auto& placedCard = dynamic_cast<Core::RessourceCard&>(currentPlayer.getBoard().getCard(r.position));
                        const unsigned int score = placedCard.getVisibleFace().getScore(currentPlayer.getBoard());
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
                        if(placeCard(*ressourceCard, currentPlayer, r.position)){
                            auto& placedCard = dynamic_cast<Core::RessourceCard&>(currentPlayer.getBoard().getCard(r.position));
                            const unsigned int score = placedCard.getVisibleFace().getScore(currentPlayer.getBoard());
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
            (*it).playCardToBoard(ressource1, {-2, 0});
            (*it).playCardToBoard(ressource2, {0, 0});
            (*it).playCardToBoard(ressource3, {2, 0});
            (*it).playCardToBoard(ressource4, {4, 0});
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

bool matchesCommonObjective (const Core::ScoreCondition* condition, Utils::Domaine goldenDomain, const std::vector<Utils::Ressource>& goldenObjects) {

    if (!condition) {
        return false;
    }

    //objectif avec pattern
    if (const auto* pat = dynamic_cast<const Core::ScoreConditionWithPattern*>(condition)) {
        return !pat->getPattern().empty() && goldenDomain == pat->getDominantDomaine();
    }

    //objectif avec objet
    //plusieurs objets différents
    else if (const auto* diff = dynamic_cast<const Core::ScoreConditionWithDifferentsObject*>(condition)) {
        const auto& objs = diff->getObjects();
        for (unsigned int i = 0; i < objs.size(); i++) {
            if (std::count(goldenObjects.begin(), goldenObjects.end(), objs[i].getObj()) > 0) {
                return true;
            }
        }
    }

    //un seul type d'objet
    else if (const auto* objCond = dynamic_cast<const Core::ScoreConditionWithObject*>(condition)) {
        return std::count(goldenObjects.begin(), goldenObjects.end(), objCond->getObj()) > 0;
    }

    return false;
}

int domaineToColumn(Utils::Domaine domaine) {
    switch (domaine) {
        case Utils::Domaine::Champignon:   // Fo
            return -2;
        case Utils::Domaine::Animal:   // An 
            return 0;
        case Utils::Domaine::Insecte:  // In
            return 2;
        case Utils::Domaine::Vegetal:  // Ve
            return 4;
        default:
            return 8;
    }
}

Utils::Vector2i Control::ControllerWithAI::findNextFreePos(const Core::Board& board, Utils::Domaine domaine) const {
    const int col = domaineToColumn(domaine);

    int y = 0;
    while (board.doesCardExist({col, y})) {
        y += 2; 
    }

    return Utils::Vector2i{col, y};
}

void Control::ControllerWithAI::playHook(Request r) {
    Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

    if (!currentPlayer.isAI()) {
        Controller::playHook(r);
        return;
    }

    std::cout << "[AI] player=" << currentPlayer.getName()
              << " isAI=" << currentPlayer.isAI()
              << " phase=" << static_cast<int>(currentPlayer.getPhase()) << "\n";

    const auto objectives = game.getCommonObjectives();

    for (unsigned int col = 0; col < 2; col++) {
        const Core::RessourceCard* ressource = game.getVisibleRessourceCard(col);
        const Core::RessourceCard* golden = game.getVisibleGoldenCard(col);

        std::cout << "[AI][col " << col << "] "
                  << "ressource=" << (ressource ? ressource->getName().toStdString() : "NULL")
                  << " | golden=" << (golden ? golden->getName().toStdString() : "NULL") << "\n";

        Request drawReq;
        drawReq.type = Control::ActionType::DrawCard;
        drawReq.drawSlot = static_cast<int>(col + 1);

        bool giveFivePoints = false;
        bool matchesObjectives = false;
        bool playable = false;
        unsigned int goldenScore = 0;

        if (golden != nullptr) {
            auto& visibleFace = golden->getVisibleFace();
            playable = visibleFace.isPlayable(currentPlayer.getBoard());
            goldenScore = visibleFace.getScore(currentPlayer.getBoard());
            giveFivePoints = (goldenScore == 5);

            std::cout << "[AI][col " << col << "] golden check: "
                      << "isPlayable=" << playable
                      << " score=" << goldenScore
                      << " giveFive=" << giveFivePoints << "\n";

            if (auto* condFace = dynamic_cast<Core::FaceWithCondition*>(&visibleFace)) {
                for (unsigned int i = 0; i < 2; i++) {
                    if (objectives[i] && matchesCommonObjective(
                            &objectives[i]->getScoreCondition(),
                            golden->getDomaine(),
                            condFace->getRessourcesType())) {
                        matchesObjectives = true;
                        break;
                    }
                }
            }
        }

        // 1. Dorure jouable : ajout du score + retrait du marché
        if (golden && playable) {
            currentPlayer.addScore(goldenScore);

            std::cout << "[AI][col " << col << "] -> DORURE JOUEE (+" << goldenScore
                      << " pts, total=" << currentPlayer.getScore() << ")\n";

            currentPlayer.switchPhase(Utils::Phase::Drawing);
            drawReq.drawFrom = Utils::CardType::Golden;
            this->inform(drawReq);
            continue;
        }

        // 2. Dorure 5 pts ou objectif commun : mise en main -> Flip -> pose -> retrait du marché
        if (golden && (giveFivePoints || matchesObjectives)) {
            std::unique_ptr<Core::RessourceCard> goldenCopy(golden->clone());
            goldenCopy->Flip();
            const Utils::Vector2i pos = findNextFreePos(currentPlayer.getBoard(), goldenCopy->getDomaine());

            currentPlayer.addCardToHand(*goldenCopy);
            currentPlayer.switchPhase(Utils::Phase::Playing);
            const bool placed = currentPlayer.playCardToBoard(*goldenCopy, pos);

            std::cout << "[AI][col " << col << "] -> DORURE POSEE en ("
                      << pos.x << "," << pos.y << ") ok=" << placed << "\n";

            currentPlayer.switchPhase(Utils::Phase::Drawing);
            drawReq.drawFrom = Utils::CardType::Golden;
            this->inform(drawReq);
            continue;
        }

        // 3. Carte ressource : clonage avant pioche -> mise en main -> Flip -> pose -> retrait du marché
        if (ressource) {
            std::unique_ptr<Core::RessourceCard> ressourceCopy(ressource->clone());
            ressourceCopy->Flip();
            const Utils::Vector2i pos = findNextFreePos(currentPlayer.getBoard(), ressourceCopy->getDomaine());

            currentPlayer.addCardToHand(*ressourceCopy);
            currentPlayer.switchPhase(Utils::Phase::Playing);
            const bool placed = currentPlayer.playCardToBoard(*ressourceCopy, pos);

            std::cout << "[AI][col " << col << "] -> RESSOURCE POSEE en ("
                      << pos.x << "," << pos.y << ") ok=" << placed << "\n";

            currentPlayer.switchPhase(Utils::Phase::Drawing);
            drawReq.drawFrom = Utils::CardType::Ressource;
            this->inform(drawReq);
            continue;
        }
    }

    currentPlayer.switchPhase(Utils::Phase::Playing);
    game.nextTurn();
}


void Control::ControllerWithAI::drawHook(Request r){
    Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

    if (!currentPlayer.isAI()) {
        Controller::drawHook(r);
        if (game.getCurrentPlayingPlayer().isAI()) {
            playAITurn();
        }
        return;
    }

    else {
        if (game.getCurrentPlayingPlayer().getPhase() != Phase::Drawing) {
                return;
            }

        View::Viewer& viewer = this->viewer;
        bool drawSucceeded = false;
        
        if (r.drawSlot >= 1 && r.drawSlot <= 2 && r.drawFrom == Utils::CardType::Ressource) {
            // Prendre une carte Ressource du marché.
            drawSucceeded = game.takeMarketRessourceCard(static_cast<std::size_t>(r.drawSlot - 1));
            }

        else if (r.drawSlot >= 1 && r.drawSlot <= 2 && r.drawFrom == Utils::CardType::Golden) {
            // Prendre une carte Dorée du marché.
            drawSucceeded = game.takeMarketGoldenCard(static_cast<std::size_t>(r.drawSlot - 1));
            }

        if (drawSucceeded) {
            if (currentPlayer.getHandCount() > 0) {
                const unsigned int lastIndex = currentPlayer.getHandCount();
                if (Core::Card* drawn = currentPlayer.getCardAtIndex(lastIndex)) {
                    currentPlayer.removeCardFromHand(drawn->getName().toStdString());
                }
            }
            currentPlayer.switchPhase(Utils::Phase::Playing);
        }
        
        else {
            viewer.printMessage("La pioche IA a échouée.");
        }
    }
}

void Control::ControllerWithAI::playAITurn() {
    Core::Player& aiPlayer = game.getCurrentPlayingPlayer();
    if (!aiPlayer.isAI()) {
        return;
    }
    // L'IA démarre toujours son tour par l'analyse des 2 colonnes (phase Playing).
    // C'est playHook() qui passera ensuite en phase Drawing avec le bon drawSlot (1 ou 2).
    aiPlayer.switchPhase(Utils::Phase::Playing);

    Request r{};
    r.type = Control::ActionType::PlayCard;
    this->inform(r);
}

void Control::Controller::inform(Request r){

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

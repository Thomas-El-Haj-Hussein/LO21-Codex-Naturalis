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

namespace {
    struct NeighborCheck{
        int xOffset;
        int yOffset;
        Utils::SlotPosition corner;
    };

    struct CoveredNeighbor{
        Core::RessourceCard* card;
        Utils::SlotPosition corner;
    };

    // Correspondance des positions diagonales avec le coin du voisin recouvert.
    constexpr std::array<NeighborCheck, 4> neighborChecks{{
        {-1, -1, Utils::SlotPosition::TopRight},
        {1, 1, Utils::SlotPosition::BottomLeft},
        {-1, 1, Utils::SlotPosition::BottomRight},
        {1, -1, Utils::SlotPosition::TopLeft}
    }};

    // Ignore les coordonnées voisines qui sortent de la plage représentable par Vector2i.
    bool getNeighborPosition(const Utils::Vector2i& position,
                             const NeighborCheck& neighbor,
                             Utils::Vector2i& neighborPosition){
        const long long x = static_cast<long long>(position.x) + neighbor.xOffset;
        const long long y = static_cast<long long>(position.y) + neighbor.yOffset;
        if(x < std::numeric_limits<int>::min()
            || x > std::numeric_limits<int>::max()
            || y < std::numeric_limits<int>::min()
            || y > std::numeric_limits<int>::max()){
            return false;
        }

        neighborPosition = {static_cast<int>(x), static_cast<int>(y)};
        return true;
    }
}

Control::Controller::Controller(Core::Game& game)
    : game(game), currentPhase(Phase::Playing), placementSucceeded(false){
}

// Vérifie les piles, distribue les cartes de départ et mémorise l'identité des Starters.

void Control::Controller::prepareObjectivesForCurrentPlayer(){
    auto& players = game.getPlayers();
    Pile& objectivePile = game.getPile(CardType::Goal);

    if(objectivePlayerIndex >= players.size()){
        throw std::logic_error("Indice de joueur invalide pour la sélection des objectifs.");
    }

    if(static_cast<std::size_t>(objectivePile.getCount()) < 2){
        throw std::logic_error("Il ne reste pas assez d'objectifs dans la pile.");
    }

    // Pioche des deux objectifs proposés.
    std::unique_ptr<Card> firstCard = objectivePile.PickCard();
    std::unique_ptr<Card> secondCard = objectivePile.PickCard();

    if(!firstCard || !secondCard){
        throw std::logic_error("Impossible de piocher les deux objectifs.");
    }

    // Vérification du type réel des cartes.
    auto* firstRaw = dynamic_cast<ObjectiveCard*>(firstCard.get());
    auto* secondRaw = dynamic_cast<ObjectiveCard*>(secondCard.get());

    if(firstRaw == nullptr || secondRaw == nullptr){
        throw std::logic_error("La pile Objectif contient une carte de type incorrect.");
    }

    // Transfert de propriété vers les attributs du Controller.
    firstCard.release();
    secondCard.release();

    firstObjective.reset(firstRaw);
    secondObjective.reset(secondRaw);

    // Affichage des deux objectifs proposés.
    View::ConsoleViewer& viewer = View::ConsoleViewer::getInstance();
    viewer.clearScreen();

    // 1. Afficher les piles disponibles.
    viewer.printPiles(
        game.getPile(CardType::Ressource),
        game.getPile(CardType::Golden),
        game.getPile(CardType::Goal)
    );

    // 2. Afficher les quatre cartes du Shop.
    viewer.printMarket(
        game.getVisibleRessourceCard(0),
        game.getVisibleRessourceCard(1),
        game.getVisibleGoldenCard(0),
        game.getVisibleGoldenCard(1)
    );

    // 3. Afficher les deux objectifs communs.
    const auto commonObjectives = game.getCommonObjectives();

    viewer.printCommonObjectives(
        commonObjectives[0],
        commonObjectives[1]
    );
}

void Control::Controller::setupGame(){
    if(setupState != SetupState::NotStarted){
        throw std::logic_error("L'initialisation de la partie a déjà commencé.");
    }

    setupState = SetupState::InProgress;

    struct SetupFailureGuard{
        SetupState& state;
        bool active = true;

        ~SetupFailureGuard(){
            if(active && state == SetupState::InProgress){
                state = SetupState::Failed;
            }
        }
    } failureGuard{setupState};

    const auto failSetup = [this](const char* message){
        setupState = SetupState::Failed;
        throw std::logic_error(message);
    };

    auto& players = game.getPlayers();

    if(players.empty()){
        failSetup("Impossible d'initialiser une partie sans joueur.");
    }

    Pile& basePile = game.getPile(CardType::Base);
    Pile& ressourcePile = game.getPile(CardType::Ressource);
    Pile& goldenPile = game.getPile(CardType::Golden);
    Pile& objectivePile = game.getPile(CardType::Goal);

    // Vérification des cartes nécessaires à la distribution.
    if(static_cast<std::size_t>(basePile.getCount()) < players.size()){
        failSetup("La pile Base ne contient pas assez de cartes pour tous les joueurs.");
    }

    if(static_cast<std::size_t>(ressourcePile.getCount()) / 2 < players.size()){
        failSetup("La pile Ressource ne contient pas deux cartes par joueur.");
    }

    if(static_cast<std::size_t>(goldenPile.getCount()) < players.size()){
        failSetup("La pile Dorée ne contient pas assez de cartes pour tous les joueurs.");
    }

    // Les deux objectifs communs ont déjà été retirés par Game.
    if(static_cast<std::size_t>(objectivePile.getCount()) / 2 < players.size()){
        failSetup("La pile Objectif ne contient pas deux objectifs secrets par joueur.");
    }

    basePile.shuffle();
    goldenPile.shuffle();
    ressourcePile.shuffle();
    objectivePile.shuffle();

    starterStates.reserve(players.size());
    chosenObjectives.reserve(players.size());

    // Distribution des cartes de départ.
    for(Core::Player& player : players){
        StarterState starterState;

        if(!player.drawCardFromPile(basePile)){
            failSetup("La pioche d'une carte Base a échoué pendant la distribution.");
        }

        const auto& hand = player.getHand();

        if(hand.empty() || hand.back() == nullptr){
            failSetup("La carte Base distribuée est introuvable dans la main.");
        }

        // Le marqueur conserve l'identité de la Starter distribuée.
        starterState.identity.reset(hand.back()->clone());

        if(!starterState.identity){
            failSetup("Impossible de mémoriser l'identité de la Starter distribuée.");
        }

        starterStates.push_back(std::move(starterState));

        if(!player.drawCardFromPile(ressourcePile)){
            failSetup("La pioche d'une carte Ressource a échoué pendant la distribution.");
        }

        if(!player.drawCardFromPile(ressourcePile)){
            failSetup("La pioche de la deuxième carte Ressource a échoué pendant la distribution.");
        }

        if(!player.drawCardFromPile(goldenPile)){
            failSetup("La pioche d'une carte Dorée a échoué pendant la distribution.");
        }
    }

    // La sélection des objectifs secrets commence avec le premier joueur.
    choosingObjectives = true;
    objectivePlayerIndex = 0;

    prepareObjectivesForCurrentPlayer();

    // Le setup reste InProgress jusqu'à la sélection de tous les objectifs.
    // On désactive le garde pour qu'un retour normal ne marque pas l'échec.
    failureGuard.active = false;
}

bool Control::Controller::canPlaceCard(const Core::Card& card,
                                       Core::Player& player,
                                       const Utils::Vector2i& position){
    // Seules les cartes de ressource, dont héritent les cartes dorées, peuvent être posées.
    if(dynamic_cast<const Core::RessourceCard*>(&card) == nullptr){
        return false;
    }

    // La parité utilise les valeurs absolues conformément à la convention de la grille.
    const long long distance = std::abs(static_cast<long long>(position.x))
        + std::abs(static_cast<long long>(position.y));
    if(distance % 2 != 0){
        return false;
    }

    const auto& cards = player.getBoard().getCards();
    const auto occupiedPosition = cards.find(position);
    if(occupiedPosition != cards.end() && occupiedPosition->second != nullptr){
        return false;
    }

    bool hasNeighbor = false;
    for(const NeighborCheck& neighbor : neighborChecks){
        Utils::Vector2i neighborPosition{};
        if(!getNeighborPosition(position, neighbor, neighborPosition)){
            continue;
        }

        const auto neighborIt = cards.find(neighborPosition);
        if(neighborIt == cards.end() || neighborIt->second == nullptr){
            continue;
        }

        hasNeighbor = true;
        Core::Face& visibleFace = neighborIt->second->getVisibleFace();
        const auto& borders = visibleFace.getBorders();
        const auto cornerIt = borders.find(neighbor.corner);

        // Un coin absent ou explicitement vide ne peut pas être recouvert.
        if(cornerIt == borders.end() || cornerIt->second == Utils::Ressource::Empty){
            return false;
        }

        // Le test sur une copie détecte un coin déjà offusqué sans modifier le plateau.
        std::unique_ptr<Core::Face> faceCopy = visibleFace.clone();
        if(!faceCopy->AddNeightboorCard(neighbor.corner)){
            return false;
        }
    }

    // Un voisin suffit, mais tous les voisins existants doivent avoir un coin disponible.
    return hasNeighbor;
}


void Control::Controller::inform(Request r){
    View::ConsoleViewer& viewer = View::ConsoleViewer::getInstance();

    // Pendant la sélection, seules les commandes autorisées sont acceptées.
    if(choosingObjectives
        && r.type != ActionType::ChooseObjective
        && r.type != ActionType::ShowHand
        && r.type != ActionType::Help
        && r.type != ActionType::Quit
        && r.type != ActionType::Invalid){

        viewer.printMessage("Vous devez choisir votre objectif secret avant de continuer.");
        return;
    }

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
            viewer.clearScreen();

            // Pendant la sélection des objectifs secrets.
            if (choosingObjectives) {
                auto& players = game.getPlayers();

                if (objectivePlayerIndex >= players.size()
                    || !firstObjective || !secondObjective) {
                    viewer.printMessage(
                        "Impossible d'afficher les cartes proposées."
                    );
                    break;
                }

                // Joueur qui doit actuellement choisir son objectif.
                Core::Player& selectingPlayer = players[objectivePlayerIndex];

                // Vérifier que le joueur consulte uniquement ses propres cartes.
                if (!r.targetPlayer.empty()
                    && r.targetPlayer != selectingPlayer.getName()) {
                    viewer.printMessage(
                        "Vous ne pouvez consulter que vos propres cartes."
                    );
                    break;
                }

                // Afficher les 4 cartes jouables et les 2 objectifs proposés.
                viewer.printInitialHandWithObjectives(
                    selectingPlayer,
                    *firstObjective,
                    *secondObjective
                );

                break;
            }

            // Après l'initialisation : joueur courant.
            Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

            if (!r.targetPlayer.empty()
                && r.targetPlayer != currentPlayer.getName()) {
                viewer.printMessage(
                    "Vous ne pouvez consulter votre main que pendant votre tour."
                );
                break;
            }

            // Afficher les 4 cartes jouables.
            viewer.printHand(currentPlayer);
            break;
        }
        case Control::ActionType::ShowSecretObjective: {

            viewer.clearScreen();
            if (setupState != SetupState::Complete) {
                viewer.printMessage(
                    "Votre objectif secret n'est pas encore disponible."
                );
                break;
            }
            Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

            try {
                viewer.printSecretObjective(
                    currentPlayer.getSecretObjective()
                );
            }
            catch (const std::logic_error& error) {
                viewer.printMessage(error.what());
            }

            break;
        }
        case Control::ActionType::ShowShop: {

            if (setupState != SetupState::Complete) {
                viewer.printMessage("Le marché sera disponible après l'initialisation de la partie.");
                break;
            }

            viewer.clearScreen();

            viewer.printMarket(
                game.getVisibleRessourceCard(0),
                game.getVisibleRessourceCard(1),
                game.getVisibleGoldenCard(0),
                game.getVisibleGoldenCard(1)
            );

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
            Core::Player& currentPlayer = game.getCurrentPlayingPlayer();

            if(r.cardIndex <= 0
                || static_cast<unsigned int>(r.cardIndex) > currentPlayer.getHandCount()){
                viewer.printMessage("Index de carte invalide : choisissez un numéro de carte présent dans votre main.");
                break;
            }

            Core::Card* selectedCard = currentPlayer.getCardAtIndex(
                static_cast<unsigned int>(r.cardIndex));

            if(selectedCard == nullptr){
                viewer.printMessage("La carte sélectionnée est introuvable dans votre main.");
                break;
            }

            unsigned int score = 0;

            if(auto* resourceCard = dynamic_cast<Core::RessourceCard*>(selectedCard)){
                score = resourceCard->getVisibleFace().getScore(currentPlayer.getBoard());
            }

            if(!placeCard(*selectedCard, currentPlayer, r.position)){
                viewer.printMessage("Placement refusé : la carte, la position ou les règles de pose ne sont pas valides.");
                break;
            }

            currentPlayer.addScore(score);
            if (placementSucceeded) {
                const PhaseTransitionResult transition = giveNextPhase();

                if (transition != PhaseTransitionResult::DrawingStarted) {
                    viewer.printMessage("Impossible de passer à la phase de pioche.");
                }
                else {
                    // Afficher les piles disponibles.
                    viewer.printPiles(
                        game.getPile(CardType::Ressource),
                        game.getPile(CardType::Golden),
                        game.getPile(CardType::Goal)
                    );
                    
                    // Afficher les quatre cartes du Shop.
                    viewer.printMarket(
                        game.getVisibleRessourceCard(0),
                        game.getVisibleRessourceCard(1),
                        game.getVisibleGoldenCard(0),
                        game.getVisibleGoldenCard(1)
                    );
                }
            }

            break;
        }
        case Control::ActionType::ShowCommonObjectives: {
            viewer.clearScreen();

            const auto commonObjectives = game.getCommonObjectives();

            viewer.printCommonObjectives(
                commonObjectives[0],
                commonObjectives[1],
                "OBJECTIFS COMMUNS",
                "Objectif 1",
                "Objectif 2"
            );

            break;
        }
        case Control::ActionType::FlipCard: {
            if(setupState != SetupState::Complete
                || currentPhase != Phase::Playing
                || placementSucceeded){
                viewer.printMessage("Impossible de retourner une carte pendant cette phase.");
                break;
            }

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
                viewer.printMessage("Cette carte ne peut pas être retournée.");
            }

            break;
        }

        case Control::ActionType::DrawCard: {

            if (currentPhase != Phase::Drawing) {
                viewer.printMessage("Vous devez poser une carte avant de piocher.");
                break;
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

                viewer.printPiles(
                    game.getPile(CardType::Ressource),
                    game.getPile(CardType::Golden),
                    game.getPile(CardType::Goal)
                );
                viewer.printMarket(
                    game.getVisibleRessourceCard(0),
                    game.getVisibleRessourceCard(1),
                    game.getVisibleGoldenCard(0),
                    game.getVisibleGoldenCard(1)
                );
                // Passage au joueur suivant.
                game.nextTurn();

                // Réinitialisation pour le nouveau tour.
                currentPhase = Phase::Playing;
                placementSucceeded = false;

            }
            else {
                viewer.printMessage("La pioche a échoué. Réessayez.");
            }

            break;
        }
        case Control::ActionType::ChooseObjective: {
            if(!choosingObjectives || setupState != SetupState::InProgress){
                viewer.printMessage("Aucune sélection d'objectif n'est en cours.");
                break;
            }

            if(r.cardIndex != 1 && r.cardIndex != 2){
                viewer.printMessage("Choix invalide : tapez objectif 1 ou objectif 2.");
                break;
            }

            if(objectivePlayerIndex >= game.getPlayers().size()
                || !firstObjective || !secondObjective){
                setupState = SetupState::Failed;
                viewer.printMessage("Erreur pendant la sélection des objectifs.");
                break;
            }

            auto& players = game.getPlayers();
            Core::Player& currentPlayer = players[objectivePlayerIndex];

            Pile& objectivePile = game.getPile(CardType::Goal);

            // Séparer l'objectif choisi de celui qui retourne dans la pile.
            std::unique_ptr<ObjectiveCard> selectedObjective;
            std::unique_ptr<ObjectiveCard> unselectedObjective;

            if(r.cardIndex == 1){
                selectedObjective = std::move(firstObjective);
                unselectedObjective = std::move(secondObjective);
            }
            else{
                selectedObjective = std::move(secondObjective);
                unselectedObjective = std::move(firstObjective);
            }

            // Le Controller conserve la propriété de l'objectif choisi.
            chosenObjectives.push_back(std::move(selectedObjective));

            // Le Player reçoit une référence vers l'objectif conservé.
            currentPlayer.setSecretObjective(*chosenObjectives.back());

            // L'objectif non choisi retourne au fond de la pile.
            objectivePile.addCardToBottom(std::move(unselectedObjective));

            viewer.printMessage("Objectif secret choisi avec succès.");

            ++objectivePlayerIndex;

            if(objectivePlayerIndex >= players.size()){
                choosingObjectives = false;
                setupState = SetupState::Complete;

                viewer.printMessage("Tous les joueurs ont choisi leur objectif secret.");
                viewer.printMessage("L'initialisation de la partie est terminée.");
            }
            else{
                try{
                    prepareObjectivesForCurrentPlayer();
                }
                catch(...){
                    setupState = SetupState::Failed;
                    throw;
                }
            }

            break;
        }
    }
}

bool Control::Controller::placeCard(const Core::Card& card,
                                    Core::Player& player,
                                    const Utils::Vector2i& position){
    if(setupState != SetupState::Complete
        || currentPhase != Phase::Playing
        || placementSucceeded){
        return false;
    }

    // L'adresse distingue le joueur actif des autres joueurs, même s'ils ont le même nom.
    if(&player != &game.getCurrentPlayingPlayer()){
        return false;
    }

    const auto& players = game.getPlayers();
    std::size_t playerIndex = 0;
    while(playerIndex < players.size() && &players[playerIndex] != &player){
        ++playerIndex;
    }
    if(playerIndex == players.size() || playerIndex >= starterStates.size()){
        return false;
    }

    StarterState& starterState = starterStates[playerIndex];
    if(!starterState.identity){
        return false;
    }

    const bool isStarter = card == *starterState.identity;
    if((!starterState.placed && !isStarter)
        || (starterState.placed && isStarter)){
        return false;
    }

    if(dynamic_cast<const Core::RessourceCard*>(&card) == nullptr){
        return false;
    }

    // Le nom permet de retrouver la carte sélectionnée dans la main.
    Core::RessourceCard* selectedCard = nullptr;
    for(Core::Card* handCard : player.getHand()){
        if(handCard == nullptr || !(*handCard == card)){
            continue;
        }

        if(selectedCard != nullptr){
            return false;
        }

        selectedCard = dynamic_cast<Core::RessourceCard*>(handCard);
        if(selectedCard == nullptr){
            return false;
        }
    }

    if(selectedCard == nullptr){
        return false;
    }

    if(const auto* goldenCard = dynamic_cast<const Core::GoldenCard*>(selectedCard)){
        // La condition d'une carte dorée est portée par son recto, quelle que soit son orientation.
        std::unique_ptr<Core::Face> rectoCopy = goldenCard->getFace(0).clone();
        if(!rectoCopy->isPlayable(player.getBoard())){
            return false;
        }
    } else if(!selectedCard->getVisibleFace().isPlayable(player.getBoard())){
        // Les autres cartes conservent la vérification de leur face actuellement visible.
        return false;
    }

    if(isStarter){
        if(position.x != 0 || position.y != 0){
            return false;
        }

        const auto& boardCards = player.getBoard().getCards();
        for(const auto& boardEntry : boardCards){
            if(boardEntry.second != nullptr){
                return false;
            }
        }
    } else if(!canPlaceCard(*selectedCard, player, position)){
        return false;
    }

    // Mémorise les voisins avant l'insertion; l'ajout dans la map ne déplace pas leurs cartes.
    std::array<CoveredNeighbor, 4> coveredNeighbors{};
    std::size_t coveredCount = 0;
    auto& cards = player.getBoard().getCards();
    for(const NeighborCheck& neighbor : neighborChecks){
        Utils::Vector2i neighborPosition{};
        if(!getNeighborPosition(position, neighbor, neighborPosition)){
            continue;
        }

        const auto neighborIt = cards.find(neighborPosition);
        if(neighborIt != cards.end() && neighborIt->second != nullptr){
            coveredNeighbors[coveredCount++] = {neighborIt->second, neighbor.corner};
        }
    }

    // Player retire la carte uniquement si l'insertion effective dans Board réussit.
    if(!player.playCardToBoard(*selectedCard, position)){
        return false;
    }

    // L'offuscation n'a lieu qu'après la pose réussie.
    for(std::size_t i = 0; i < coveredCount; ++i){
        if(!coveredNeighbors[i].card->getVisibleFace().AddNeightboorCard(coveredNeighbors[i].corner)){
            throw std::logic_error("Un coin voisin validé n'a pas pu être offusqué après la pose.");
        }
    }

    if(isStarter){
        starterState.placed = true;
    }

    // L'indicateur n'est activé qu'après l'insertion et l'offuscation de tous les coins concernés.
    else{
        placementSucceeded = true;
    }
    return true;

}

Control::Controller::PhaseTransitionResult Control::Controller::giveNextPhase(){
    // Vérifie qu'une partie active existe avant de modifier l'état de phase.
    (void)game.getCurrentPlayingPlayer();

    if(currentPhase == Phase::Playing){
        if(!placementSucceeded){
            return PhaseTransitionResult::PlacementNotSucceeded;
        }

        currentPhase = Phase::Drawing;
        return PhaseTransitionResult::DrawingStarted;
    }

    // Aucune API du Model ne permet au Controller de confirmer une vraie pioche.
    // Le tour reste donc bloqué ici plutôt que d'avancer sur une pioche supposée.
    return PhaseTransitionResult::DrawNotConfirmed;
}

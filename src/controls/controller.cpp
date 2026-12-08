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
void Control::Controller::setupGame(){
    if(setupState != SetupState::NotStarted){
        throw std::logic_error("L'initialisation de la partie a déjà commencé.");
    }

    setupState = SetupState::InProgress;
    struct SetupFailureGuard{
        SetupState& state;
        ~SetupFailureGuard(){
            if(state == SetupState::InProgress){
                state = SetupState::Failed;
            }
        }
    } failureGuard{setupState};

    const auto failSetup = [this](const char* message){
        setupState = SetupState::Failed;
        throw std::logic_error(message);
    };

    auto& players = game.getPlayers();
    Pile& basePile = game.getPile(CardType::Base);
    Pile& ressourcePile = game.getPile(CardType::Ressource);
    Pile& goldenPile = game.getPile(CardType::Golden);
    if(static_cast<std::size_t>(basePile.getCount()) < players.size()){
        failSetup("La pile Base ne contient pas assez de cartes pour tous les joueurs.");
    }
    if(static_cast<std::size_t>(ressourcePile.getCount()) / 2 < players.size()){
        failSetup("La pile Ressource ne contient pas deux cartes par joueur.");
    }
    if(static_cast<std::size_t>(goldenPile.getCount()) < players.size()){
        failSetup("La pile Dorée ne contient pas assez de cartes pour tous les joueurs.");
    }

    basePile.shuffle();
    goldenPile.shuffle();
    ressourcePile.shuffle();
    game.getPile(CardType::Goal).shuffle();

    starterStates.reserve(players.size());

    for(Core::Player& player : players){
        StarterState starterState;
        if(!player.drawCardFromPile(basePile)){
            failSetup("La pioche d'une carte Base a échoué pendant la distribution.");
        }

        const auto& hand = player.getHand();
        if(hand.empty() || hand.back() == nullptr){
            failSetup("La carte Base distribuée est introuvable dans la main.");
        }

        // Le marqueur conserve le nom sans remplacer la Starter détenue par la main.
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

    setupState = SetupState::Complete;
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
        Core::RessourceCard* _c = nullptr;
        switch(r.type){
            case Control::ActionType::Help:
                viewer.clearScreen();
                viewer.printHelp();
                break;
            case Control::ActionType::ShowHand:
                viewer.clearScreen();
                viewer.printHand(game.getCurrentPlayingPlayer());
                break;
            case Control::ActionType::ShowBoard:
                viewer.clearScreen();
                viewer.printBoard(game.getCurrentPlayingPlayer());
                break;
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
                break;
            }
            case Control::ActionType::FlipCard:
                _c = dynamic_cast<RessourceCard*>(game.getCurrentPlayingPlayer().getCardAtIndex(r.cardIndex));
                if(_c){
                    _c->Flip();
                    viewer.clearScreen();
                    viewer.printHand(game.getCurrentPlayingPlayer());
                }
                else{
                    viewer.printMessage("On ne peut pas retourner une Carte Objective.");
                }
                break;
            case Control::ActionType::DrawCard:
                if(game.getCurrentPlayingPlayer().drawCardFromPile(game.getPile(r.drawFrom))){
                    viewer.clearScreen();
                    game.nextTurn();
                }
                break;
            case Control::ActionType::Save:
                Json::JsonHandler::getInstance()->WriteGame(game,r.saveLocation);
                break;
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
    placementSucceeded = true;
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

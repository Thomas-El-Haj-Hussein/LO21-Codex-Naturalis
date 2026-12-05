#include "controller.h"
#include <array>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <stdexcept>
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

void Control::Controller::setupGame(){
    game.getPile(CardType::Base).shuffle();
    game.getPile(CardType::Golden).shuffle();
    game.getPile(CardType::Ressource).shuffle();
    game.getPile(CardType::Goal).shuffle();

    for(auto it = game.getPlayers().begin(); it != game.getPlayers().end(); it++){
        (*it).drawCardFromPile(game.getPile(CardType::Base));
        (*it).drawCardFromPile(game.getPile(CardType::Ressource));
        (*it).drawCardFromPile(game.getPile(CardType::Golden));
    }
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
            case Control::ActionType::PlayCard:
                _c = dynamic_cast<RessourceCard*>(game.getCurrentPlayingPlayer().getCardAtIndex(r.cardIndex));
                if(_c){
                    if(_c->getVisibleFace().isPlayable(game.getCurrentPlayingPlayer().getBoard())){
                        const unsigned int score = _c->getVisibleFace().getScore(game.getCurrentPlayingPlayer().getBoard());
                        if(game.getCurrentPlayingPlayer().playCardToBoard(*_c, r.position)){
                            game.getCurrentPlayingPlayer().addScore(score);
                        }
                    }
                    else{
                        viewer.printMessage("Vous ne remplissez pas les conditions pour poser cette carte");
                    }
                }
                break;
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
    }
}

bool Control::Controller::placeCard(const Core::Card& card,
                                    Core::Player& player,
                                    const Utils::Vector2i& position){
    if(currentPhase != Phase::Playing || placementSucceeded){
        return false;
    }

    // L'adresse distingue le joueur actif des autres joueurs, même s'ils ont le même nom.
    if(&player != &game.getCurrentPlayingPlayer()){
        return false;
    }

    if(dynamic_cast<const Core::RessourceCard*>(&card) == nullptr){
        return false;
    }

    // Le nom est l'identifiant convenu; une correspondance multiple est ambiguë.
    Core::RessourceCard* selectedCard = nullptr;
    for(Core::Card* handCard : player.getHand()){
        if(handCard == nullptr || handCard->getName() != card.getName()){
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

    if(!canPlaceCard(*selectedCard, player, position)){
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

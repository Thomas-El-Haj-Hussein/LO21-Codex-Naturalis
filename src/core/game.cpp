#include "game.h"
#include <stdexcept>

using namespace Core;

Game::Game()
    : resourcePile(Utils::CardType::Ressource),
      goldenPile(Utils::CardType::Golden),
      shop(resourcePile, goldenPile),
      playing(nullptr),
      phase(GamePhase::WaitingForCard) {}

void Game::startGame(const std::vector<std::string>& playerNames) {
    if(playerNames.empty()){
        throw std::invalid_argument("Partie sans joueur");
    }
    if(playerNames.size() > 4){
        throw std::invalid_argument("Une partie accepte au maximum quatre joueurs");
    }
    for(size_t i = 0; i < playerNames.size(); ++i){
        if(playerNames[i].empty()){
            throw std::invalid_argument("Le nom d'un joueur ne peut pas etre vide");
        }
        for(size_t j = 0; j < i; ++j){
            if(playerNames[i] == playerNames[j]){
                throw std::invalid_argument("Les noms des joueurs doivent etre uniques");
            }
        }
    }

    players.clear();
    for(const std::string& name : playerNames){
        players.push_back(Player(name));
    }
    playing = &players.front();
    phase = GamePhase::WaitingForCard;

    Face resourceFace(1);
    resourceFace.AddSlot(Utils::SlotPosition::TopLeft, Utils::Ressource::Animal);
    resourceFace.AddSlot(Utils::SlotPosition::BottomRight, Utils::Ressource::Empty);
    RessourceCard resource("Frog", Utils::Domaine::Animal, resourceFace);

    FaceWithCondition goldenFace(2);
    GoldenCard golden("Bear", Utils::Domaine::Animal, goldenFace);

    resourcePile.clear();
    goldenPile.clear();
    resourcePile.addCard(resource);
    resourcePile.addCard(resource);
    goldenPile.addCard(golden);
    goldenPile.addCard(golden);

    shop.setup();

    for(Player& player : players){
        player.addCardToHand(resource);
        player.addCardToHand(resource);
        player.addCardToHand(golden);
    }
}

Player& Game::getCurrentPlayer() {
    if(playing == nullptr){
        throw "Aucun joueur courant";
    }
    return *playing;
}

const Player& Game::getCurrentPlayer() const {
    if(playing == nullptr){
        throw "Aucun joueur courant";
    }
    return *playing;
}

Player& Game::getPlayer(const std::string& name) {
    for(Player& player : players){
        if(player.getName() == name){
            return player;
        }
    }
    throw "Joueur inexistant";
}

bool Game::playCard(size_t handIndex, Utils::Vector2i position,
                    unsigned int faceIndex) {
    if(playing == nullptr || phase != GamePhase::WaitingForCard){
        return false;
    }

    const std::vector<Card*>& hand = playing->getHand();
    if(handIndex >= hand.size()){
        return false;
    }

    auto* resourceCard = dynamic_cast<RessourceCard*>(hand[handIndex]);
    if(resourceCard == nullptr){
        return false;
    }

    Board& board = playing->getBoard();
    if(!board.canPlace(*resourceCard, position, faceIndex)){
        return false;
    }

    unsigned int points = board.placeCard(*resourceCard, position, faceIndex);
    if(!board.doesCardExist(position)){
        return false;
    }

    playing->removeCardFromHand(handIndex);
    playing->addScore(points);
    phase = GamePhase::WaitingForDraw;
    return true;
}

// Pioche une carte et termine le tour en passant l'autorité à Game::nextTurn.
bool Game::drawCard(DrawSource source) {
    if(playing == nullptr || phase != GamePhase::WaitingForDraw){
        return false;
    }

    Card* drawn = nullptr;
    std::unique_ptr<RessourceCard> resource;
    std::unique_ptr<GoldenCard> golden;

    switch(source){
        case DrawSource::ResourceVisible0:
            resource = shop.takeVisibleResource(0);
            break;
        case DrawSource::ResourceVisible1:
            resource = shop.takeVisibleResource(1);
            break;
        case DrawSource::GoldenVisible0:
            golden = shop.takeVisibleGolden(0);
            break;
        case DrawSource::GoldenVisible1:
            golden = shop.takeVisibleGolden(1);
            break;
        case DrawSource::ResourcePile:
            resource.reset(static_cast<RessourceCard*>(
                resourcePile.PickCard().release()));
            break;
        case DrawSource::GoldenPile:
            golden.reset(static_cast<GoldenCard*>(
                goldenPile.PickCard().release()));
            break;
    }

    if(resource){
        drawn = resource.get();
    }
    else if(golden){
        drawn = golden.get();
    }
    if(drawn == nullptr){
        return false;
    }

    playing->addCardToHand(*drawn);
    nextTurn();
    return true;
}

void Game::nextTurn() {
    if(playing == nullptr || players.empty()){
        return;
    }

    for(size_t i = 0; i < players.size(); ++i){
        if(&players[i] == playing){
            playing = &players[(i + 1) % players.size()];
            phase = GamePhase::WaitingForCard;
            return;
        }
    }
}

#include "board.h"
#include <stdexcept>
#include "player.h"
using namespace Core;

unsigned int Board::getRessourceCount(Utils::Ressource ressource){
    unsigned int count = 0;
    for(auto it = cards.begin(); it != cards.end(); it++){
        Face f = it->second->getVisibleFace();
        count += f.getRessourceCount(ressource);
    }
    return count;
}

void Board::addCard(Utils::Vector2i pos, RessourceCard& card){
    if(cards[pos]){
        return; // Une carte existe déjà à cet emplacement
    }
    else{
        cards[pos] = &card;
    }
}

void Board::addObjectiveCard(ObjectiveCard& card){
    secretObjective = &card;
}

bool Board::doesCardExist(Utils::Vector2i pos){
    if(cards[pos]){
        return true;
    }
    return false;
}

Card& Board::getCard(Utils::Vector2i pos){
    return *(cards[pos]);
}

void Shop::initializeMarket(){
    for(std::size_t slot = 0; slot < 2; ++slot){
        if(cardsRessource[slot] || ressources.isEmpty()){
            continue;
        }

        if(dynamic_cast<RessourceCard*>(&ressources.ShowTopCard()) == nullptr){
            throw std::logic_error("La pile Ressource contient une carte de type inattendu.");
        }

        std::unique_ptr<Card> card = ressources.PickCard();
        auto* resourceCard = dynamic_cast<RessourceCard*>(card.get());
        if(resourceCard == nullptr){
            throw std::logic_error("La pile Ressource contient une carte de type inattendu.");
        }
        card.release();
        cardsRessource[slot].reset(resourceCard);
    }

    for(std::size_t slot = 0; slot < 2; ++slot){
        if(cardsGolden[slot] || golden.isEmpty()){
            continue;
        }

        if(dynamic_cast<GoldenCard*>(&golden.ShowTopCard()) == nullptr){
            throw std::logic_error("La pile Dorée contient une carte de type inattendu.");
        }

        std::unique_ptr<Card> card = golden.PickCard();
        auto* goldenCard = dynamic_cast<GoldenCard*>(card.get());
        if(goldenCard == nullptr){
            throw std::logic_error("La pile Dorée contient une carte de type inattendu.");
        }
        card.release();
        cardsGolden[slot].reset(goldenCard);
    }
}

const RessourceCard* Shop::getVisibleRessourceCard(std::size_t slot) const{
    if(slot >= 2){
        return nullptr;
    }
    return cardsRessource[slot].get();
}

const GoldenCard* Shop::getVisibleGoldenCard(std::size_t slot) const{
    if(slot >= 2){
        return nullptr;
    }
    return cardsGolden[slot].get();
}
bool Shop::takeRessourceCard(std::size_t slot, Player& player) {
    if (slot >= 2 || !cardsRessource[slot]) {
        return false;
    }

    player.addCardToHand(*cardsRessource[slot]);
    cardsRessource[slot].reset();

    initializeMarket();
    return true;
}

bool Shop::takeGoldenCard(std::size_t slot, Player& player) {
    if (slot >= 2 || !cardsGolden[slot]) {
        return false;
    }

    player.addCardToHand(*cardsGolden[slot]);
    cardsGolden[slot].reset();

    initializeMarket();
    return true;
}
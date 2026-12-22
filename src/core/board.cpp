#include "board.h"
#include <stdexcept>
#include "json.h"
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

bool Board::doesCardExist(Utils::Vector2i pos) const {
    const auto it = cards.find(pos);
    return it != cards.end() && it->second != nullptr;
}

Card& Board::getCard(Utils::Vector2i pos){
    return *(cards[pos]);
}

void Shop::rebindPiles(Pile& r, Pile& g){
    ressources = &r;
    golden = &g;
}

void Shop::initializeMarket(){
    for(std::size_t slot = 0; slot < 2; ++slot){
        if(cardsRessource[slot] || ressources->isEmpty()){
            continue;
        }

        if(dynamic_cast<RessourceCard*>(&ressources->ShowTopCard()) == nullptr){
            throw std::logic_error("La pile Ressource contient une carte de type inattendu.");
        }

        std::unique_ptr<Card> card = ressources->PickCard();
        auto* resourceCard = dynamic_cast<RessourceCard*>(card.get());
        if(resourceCard == nullptr){
            throw std::logic_error("La pile Ressource contient une carte de type inattendu.");
        }
        card.release();
        cardsRessource[slot].reset(resourceCard);
    }

    for(std::size_t slot = 0; slot < 2; ++slot){
        if(cardsGolden[slot] || golden->isEmpty()){
            continue;
        }

        if(dynamic_cast<GoldenCard*>(&golden->ShowTopCard()) == nullptr){
            throw std::logic_error("La pile Dorée contient une carte de type inattendu.");
        }

        std::unique_ptr<Card> card = golden->PickCard();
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

QJsonObject Board::toJson() const{
    QJsonObject json;

    QMap<Utils::Vector2i,RessourceCard*> qboard = QMap<Utils::Vector2i,RessourceCard*>(cards);

    for(auto it = qboard.begin(); it != qboard.end(); it++){
        // Maybe create a method in Vector2i to convert to QString
        QString coords = QString::fromStdString(it.key().toString());
        QJsonObject card = it.value()->toJson();

        if(dynamic_cast<Core::GoldenCard*>(*it)){
            card["type"] = "golden";
        }
        else if(dynamic_cast<Core::RessourceCard*>(*it)){
            card["type"] = "ressource";
        }
        else if(dynamic_cast<Core::ObjectiveCard*>(*it)){
            card["type"] = "objective";
        }
        
        //Get the VisibleFace before saving it into card
        card["recto"] = it.value()->getVisibleFace().toJson(); // Override recto to the actual VisibleFace, we do not need hidded Face

        json.insert(coords,card);
    }

    return json;
}

QJsonObject Shop::toJson() const{
    QJsonObject json;

    json["firstRessource"] = this->cardsRessource[0]->toJson();
    json["secondRessource"] = this->cardsRessource[1]->toJson();
    json["firstGolden"] = this->cardsGolden[0]->toJson();
    json["secondGolden"] = this->cardsGolden[1]->toJson();

    return json;
}

Board Board::fromJson(const QJsonObject json){
    Board board;

    for(auto it = json.begin(); it != json.end(); it++){
        Vector2i pos = Vector2i::fromString(it.key().toStdString());
        QJsonObject _c = it.value().toObject();
        if(_c["type"] == "ressource"){
            RessourceCard* r = RessourceCard::fromJson(_c).clone();
            board.addCard(pos, *r);
        }
        else if(_c["type"] == "golden"){
            GoldenCard* g = GoldenCard::fromJson(_c).clone();
            board.addCard(pos, *g);
        }
    }

    return board;
}

Shop Shop::fromJson(const QJsonObject json, Pile& r, Pile& d){
    RessourceCard r1 = RessourceCard::fromJson(json.value("firstRessource").toObject());
    RessourceCard r2 = RessourceCard::fromJson(json.value("secondRessource").toObject());
    GoldenCard g1 = GoldenCard::fromJson(json.value("firstGolden").toObject());
    GoldenCard g2 = GoldenCard::fromJson(json.value("secondGolden").toObject());
    
    return Shop(r,d,r1,r2,g1,g2);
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
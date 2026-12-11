#include "game.h"
#include "player.h"

using namespace Core;

Game::Game()
    : ressourcePile(Pile(CardType::Ressource)),
      goldenPile(Pile(CardType::Golden)),
      objectivePile(Pile(CardType::Goal)),
      basePile(Pile(CardType::Base)),
      shop(ressourcePile, goldenPile),
      playingIndex(0) {
    basePile.shuffle();
    ressourcePile.shuffle();
    goldenPile.shuffle();
    objectivePile.shuffle();

    shop.initializeMarket();

    const unsigned int objectiveCount = objectivePile.getCount();
    if(objectiveCount < 2){
        throw std::logic_error("La pile d'objectifs doit contenir au moins deux cartes.");
    }

    std::unique_ptr<Card> firstCard = objectivePile.PickCard();
    std::unique_ptr<Card> secondCard = objectivePile.PickCard();
    if(objectivePile.getCount() != objectiveCount - 2){
        throw std::logic_error("Le retrait des objectifs communs a échoué.");
    }

    auto* firstObjective = dynamic_cast<ObjectiveCard*>(firstCard.get());
    auto* secondObjective = dynamic_cast<ObjectiveCard*>(secondCard.get());
    if(firstObjective == nullptr || secondObjective == nullptr){
        throw std::logic_error("La pile d'objectifs contient une carte de type incorrect.");
    }

    firstCard.release();
    secondCard.release();
    commonObjective1.reset(firstObjective);
    commonObjective2.reset(secondObjective);
}

Player& Game::getPlayer(const string& name){
    for(auto it = players.begin(); it != players.end();it++){
        if(it->getName() == name){
            return *it;
        }
    }
    throw "Player doesnt exist";
};

Player& Game::getPlayer(const Player& player){
    for(auto it = players.begin(); it != players.end();it++){
        if(it->getName() == player.getName()){
            return *it;
        }
    }
    throw "Player doesnt exist";
}

void Game::givePoints(Player& p, int points){
    for(auto it = players.begin(); it != players.end(); it++){
        if(p.getName() == it->getName()){
            it->addScore(points);
        }
    }
}


    // Sans joueur, il n'y a pas de tour à avancer.
void Game::nextTurn(){
    if(players.empty()){
        return;
    }
    playingIndex = (playingIndex + 1) % players.size();
    ++turnNumber;
}

QJsonObject Game::toJson() const{
    QJsonObject json;
    json["base"] = this->basePile.toJson();
    json["ressource"] = this->ressourcePile.toJson();
    json["golden"] = this->goldenPile.toJson();
    json["objective"] = this->objectivePile.toJson();

    json["turn"] = (int)turnNumber;

    QJsonObject qplayers;

    for(int i = 0; i < players.size(); i++){
        qplayers.insert(QString::number(i),players.at(i).toJson());
    }

    json["players"] = qplayers;
    json["playing"] = (int)playingIndex; // The compilateur will handle it

    json["commonObj1"] = this->commonObjective1.get()->toJson();
    json["commonObj2"] = this->commonObjective2.get()->toJson();


    json["shop"] = this->shop.toJson();

    return json;
}

Game Game::fromJson(const QJsonObject json){
    
    QJsonObject qplayers = json.value("players").toObject();
    vector<Player> _players;

    std::size_t i = json.value("playing").toInt();
    std::size_t t = json.value("turn").toInt();
 
    for(auto it = qplayers.begin(); it != qplayers.end(); it++){
        _players.push_back(Player::fromJson(it.value().toObject()));
    }

    Pile _baseCards = Pile::fromJson(json.value("base").toObject().value("cards").toObject(), Utils::CardType::Base); // Not proud
    Pile _ressourceCards = Pile::fromJson(json.value("ressource").toObject().value("cards").toObject(), Utils::CardType::Ressource);
    Pile _goldenCards = Pile::fromJson(json.value("golden").toObject().value("cards").toObject(), Utils::CardType::Golden);
    Pile _objectiveCards = Pile::fromJson(json.value("objective").toObject().value("cards").toObject(), Utils::CardType::Goal);

    ObjectiveCard _commonObj1 = ObjectiveCard::fromJson(json.value("commonObj1").toObject());
    ObjectiveCard _commonObj2 = ObjectiveCard::fromJson(json.value("commonObj2").toObject());

    Shop shop = Shop::fromJson(json.value("shop").toObject(),_ressourceCards,_goldenCards);

    return Game(_ressourceCards,_goldenCards,_objectiveCards,_baseCards,_commonObj1,_commonObj2,shop,_players,i,t);
}
bool Game::takeMarketRessourceCard(std::size_t slot) {
    return shop.takeRessourceCard(slot, getCurrentPlayingPlayer());
}

bool Game::takeMarketGoldenCard(std::size_t slot) {
    return shop.takeGoldenCard(slot, getCurrentPlayingPlayer());
}

const RessourceCard* Game::getVisibleRessourceCard(std::size_t slot) const {
    return shop.getVisibleRessourceCard(slot);
}

const GoldenCard* Game::getVisibleGoldenCard(std::size_t slot) const {
    return shop.getVisibleGoldenCard(slot);
}
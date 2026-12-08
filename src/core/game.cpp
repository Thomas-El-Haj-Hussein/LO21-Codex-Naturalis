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

void Game::nextTurn(){
    // Sans joueur, il n'y a pas de tour à avancer.
    if(players.empty()){
        return;
    }

    // L'indice reste stable même si l'ajout d'un joueur réalloue le vector.
    playingIndex = (playingIndex + 1) % players.size();
}

QJsonObject Game::toJson() const{
    QJsonObject json;
    json["base"] = this->basePile.toJson();
    json["ressource"] = this->ressourcePile.toJson();
    json["golden"] = this->goldenPile.toJson();
    json["objective"] = this->objectivePile.toJson();

    QJsonObject qplayers;

    for(auto it = players.begin(); it != players.end(); it++){
        qplayers.insert(QString::fromStdString(it->getName()), it->toJson());
    }

    json["players"] = qplayers;
    json["playing"] = (int)playingIndex; // The compilateur will handle it

    json["shop"] = this->shop.toJson();

    return json;
}
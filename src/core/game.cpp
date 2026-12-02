#include "game.h"
#include "player.h"

using namespace Core;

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
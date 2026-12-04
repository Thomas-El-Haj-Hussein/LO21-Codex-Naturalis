#pragma once
#include "card.h"
#include "board.h"
#include <string>
#include "utils.h"
#include <vector>
#include <cstddef>
#include <stdexcept>

namespace Core {

    class Player;

    class Game {
        Pile basePile;
        Pile ressourcePile;
        Pile goldenPile;
        Pile objectivePile;
        Shop shop;
        vector<Player> players;
        std::size_t playingIndex;
        public:
            Game() : basePile(CardType::Base), ressourcePile(Pile(CardType::Ressource)), goldenPile(Pile(CardType::Golden)), objectivePile(Pile(CardType::Goal)), shop(ressourcePile,goldenPile), playingIndex(0) {}

            // Ajoute une copie du joueur; le premier joueur ajouté devient le joueur courant.
            void addPlayer(const Player& p) {
                players.push_back(p);
                if(players.size() == 1){
                    playingIndex = 0;
                }
            }

            vector<Player>& getPlayers() {return players;}

            Player& getPlayer(const string& name);
            Player& getPlayer(const Player& player);

            // Retourne le joueur courant; signale explicitement qu'aucun joueur n'est présent.
            Player& getCurrentPlayingPlayer(){
                if(players.empty()){
                    throw std::logic_error("Aucun joueur n'a été ajouté à la partie.");
                }
                return players.at(playingIndex);
            }

            Pile& getPile(CardType ct){
                if(ct == CardType::Base){
                    return basePile;
                }
                else if(ct == CardType::Ressource){
                    return ressourcePile;
                }
                else if(ct == CardType::Golden){
                    return goldenPile;
                }
                else if(ct == CardType::Goal){
                    return objectivePile;
                }
                throw "Error";
            }
            void givePoints(Player& p, int points);
            void nextTurn();
        };
}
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
        Pile ressourcePile;
        Pile goldenPile;
        Pile objectivePile;
        Pile basePile;
        Shop shop;
        vector<Player> players;
        std::size_t playingIndex;
        public:
            Game() : ressourcePile(Pile(CardType::Ressource)), goldenPile(Pile(CardType::Golden)), objectivePile(Pile(CardType::Goal)), basePile(Pile(CardType::Base)), shop(ressourcePile,goldenPile), playingIndex(0) {
                basePile.shuffle();
                ressourcePile.shuffle();
                goldenPile.shuffle();
                objectivePile.shuffle();
            }

            /**
             * Retire une Starter de la pile Base.
             * @return La carte retirée, ou un pointeur vide si la pile est épuisée.
             */
            std::unique_ptr<Card> drawBaseCard() {
                if(basePile.isEmpty()){
                    return nullptr;
                }
                return basePile.PickCard();
            }

            // Ajoute une copie du joueur; le premier joueur ajouté devient le joueur courant.
            void addPlayer(const Player& p) {
                players.push_back(p);
                if(players.size() == 1){
                    playingIndex = 0;
                }
            }

            Player& getPlayer(const string& name);
            Player& getPlayer(const Player& player);

            // Retourne le joueur courant; signale explicitement qu'aucun joueur n'est présent.
            Player& getCurrentPlayibgPlayer(){
                if(players.empty()){
                    throw std::logic_error("Aucun joueur n'a été ajouté à la partie.");
                }
                return players.at(playingIndex);
            }

            void givePoints(Player& p, int points);
            void nextTurn();
        };
}
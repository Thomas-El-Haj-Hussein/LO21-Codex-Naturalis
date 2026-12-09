#pragma once
#include "card.h"
#include "board.h"
#include <string>
#include "utils.h"
#include <vector>
#include <cstddef>
#include <stdexcept>
#include <array>
#include <memory>

namespace Core {

    class Player;

    class Game {
        Pile ressourcePile;
        Pile goldenPile;
        Pile objectivePile;
        Pile basePile;
        std::unique_ptr<ObjectiveCard> commonObjective1;
        std::unique_ptr<ObjectiveCard> commonObjective2;
        Shop shop;
        vector<Player> players;
        std::size_t playingIndex;
        std::size_t turnNumber = 1;
        public:
            Game();

            /**
             * Retourne les deux objectifs communs en lecture seule.
             * @return Deux pointeurs vers des objectifs non modifiables détenus par Game.
             */
            std::array<const ObjectiveCard*, 2> getCommonObjectives() const {
                return {commonObjective1.get(), commonObjective2.get()};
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
            std::size_t getTurnNumber() const {
                return turnNumber;
            }

            Player& getCurrentPlayibgPlayer(){
                return getCurrentPlayingPlayer();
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
            bool takeMarketRessourceCard(std::size_t slot);
            bool takeMarketGoldenCard(std::size_t slot);

            const RessourceCard* getVisibleRessourceCard(std::size_t slot) const;
            const GoldenCard* getVisibleGoldenCard(std::size_t slot) const;
        };
}
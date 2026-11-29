#pragma once
// Etat individuel d'un joueur : main, plateau et score.

#include "card.h"
#include "board.h"
#include <string>
#include <vector>

namespace Core {

    // Etat d'un joueur : nom, main, plateau et score.
    class Player {
        private:
            std::string name;
            std::vector<Card*> hand;
            Board board;
            unsigned int score;
        public:
            explicit Player(const std::string& name);
            ~Player();
            Player(const Player& other);
            Player& operator=(const Player& other);
            // ajouté pour le controller
            const std::string& getName() const {return name;}
            // ajouté pour le controller
            unsigned int getScore() const {return score;}
            // ajouté pour le controller
            void addScore(unsigned int points) {score += points;}
            // ajouté pour le controller
            const std::vector<Card*>& getHand() const {return hand;}
            // ajouté pour le controller
            Board& getBoard(){return board;}
            // ajouté pour le controller
            const Board& getBoard() const {return board;}
            // ajouté pour le controller
            void addCardToHand(const Card& card);
            // ajouté pour le controller
            void removeCardFromHand(size_t index);
    };
}

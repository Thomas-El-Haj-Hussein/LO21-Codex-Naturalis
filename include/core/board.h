#pragma once
// Plateau d'un joueur et marche visible des cartes.
#include "utils.h"
#include <map>
#include <memory>
#include <vector>
#include "card.h"

namespace Core {
    /*! \class Board
        \author None
        \brief A class that represent the board of a Player

        Use of QMap instead of Map while be easier to handle when saving the game
    */
    // Aire de jeu d'un joueur : stockage, validation et application des cartes.
    class Board {
        private:
            std::map<Utils::Vector2i, RessourceCard*> cards;
        public:
            Board() = default;
            ~Board();
            Board(const Board& other);
            Board& operator=(const Board& other);
            void addCard(Utils::Vector2i pos, RessourceCard& card);
            bool doesCardExist(Utils::Vector2i pos) const;
            RessourceCard* getCard(Utils::Vector2i pos);
            const std::map<Utils::Vector2i, RessourceCard*>& getCards() const {return cards;}

            // ajouté pour le controller
            bool canPlace(const RessourceCard& card, Utils::Vector2i position, unsigned int faceIndex) const;
            // ajouté pour le controller
            unsigned int placeCard(RessourceCard& card, Utils::Vector2i position, unsigned int faceIndex);
            unsigned int getRessourceCount(Utils::Ressource ressource) const;
    };

    class Shop {
        private:
            std::vector<std::unique_ptr<RessourceCard>> resourceCards;
            std::vector<std::unique_ptr<GoldenCard>> goldenCards;
            Pile& resourcePile;
            Pile& goldenPile;
        public:
            Shop(Pile& resourcePile, Pile& goldenPile);
            // ajouté pour le controller
            void setup();
            // ajouté pour le controller
            const RessourceCard* getVisibleResource(unsigned int index) const;
            // ajouté pour le controller
            const GoldenCard* getVisibleGolden(unsigned int index) const;
            // ajouté pour le controller
            std::unique_ptr<RessourceCard> takeVisibleResource(unsigned int index);
            // ajouté pour le controller
            std::unique_ptr<GoldenCard> takeVisibleGolden(unsigned int index);
            // ajouté pour le controller
            bool hasVisibleResource(unsigned int index) const;
            // ajouté pour le controller
            bool hasVisibleGolden(unsigned int index) const;
    };
}
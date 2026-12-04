#pragma once
#include "utils.h"
#include <map>
#include "card.h"

namespace Core {
    /*! \class Board
        \author None
        \brief A class that represent the board of a Player

        Use of map, QMap cast to save it
    */

    class Card;

    class Board {
        private:
            map<Utils::Vector2i, RessourceCard*> cards;
            ObjectiveCard* secretObjective;
        public:
            Board() : cards(map<Utils::Vector2i, RessourceCard*>()) {}
            void addCard(Utils::Vector2i pos, RessourceCard& card);
            void addObjectiveCard(ObjectiveCard& card);
            bool doesCardExist(Utils::Vector2i pos);
            Card& getCard(Utils::Vector2i pos);
            map<Utils::Vector2i, RessourceCard*>& getCards(){return cards;}
            unsigned int getRessourceCount(Utils::Ressource ressource);
    };

    class Shop {
        private:
            vector<RessourceCard> cardsRessources;
            vector<GoldenCard> cardsGolden;
            Pile& ressources;
            Pile& golden;
        public:
            Shop(Pile& r,Pile& g) : ressources(r), golden(g) {};
            /*
                TO DO : Thessa
                Les références de Piles permettent d'accéder aux deux piles qui sont sensé remplir les tableaux :
                    cardsRessource
                    cardsGolden
                Il faut que le joueur passé en paramètre récupérer une carte qu'il choisi
                Puis remettre une carte de la Pile associé (si il en reste dans la pile)
            */
    };
}
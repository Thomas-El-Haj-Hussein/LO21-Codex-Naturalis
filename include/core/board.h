#pragma once
#include "utils.h"
#include <map>
#include <cstddef>
#include <memory>
#include "card.h"

namespace Core {
    /*! \class Board
        \author None
        \brief A class that represent the board of a Player
        Use of map, QMap cast to save it
    */

    class Card;
    class Player;

    class Board {
        private:
            map<Utils::Vector2i, RessourceCard*> cards;
            ObjectiveCard* secretObjective;
        public:
            Board() : cards(map<Utils::Vector2i, RessourceCard*>()) {}
            void addCard(Utils::Vector2i pos, RessourceCard& card);
            void addObjectiveCard(ObjectiveCard& card);
            bool doesCardExist(Utils::Vector2i pos) const;
            Card& getCard(Utils::Vector2i pos);
            map<Utils::Vector2i, RessourceCard*>& getCards(){return cards;}
            unsigned int getRessourceCount(Utils::Ressource ressource);

            QJsonObject toJson() const;
            static Board fromJson(const QJsonObject json);
    };

    class Shop {
        private:
            std::unique_ptr<RessourceCard> cardsRessource[2];
            std::unique_ptr<GoldenCard> cardsGolden[2];
            Pile* ressources;
            Pile* golden;
        public:
            Shop(Pile& r,Pile& g)
                : cardsRessource{nullptr, nullptr},
                  cardsGolden{nullptr, nullptr},
                  ressources(&r),
                  golden(&g) {}

            Shop(Pile& r, Pile& g, RessourceCard& r1, RessourceCard& r2, GoldenCard& g1, GoldenCard& g2) :
                cardsRessource{std::make_unique<RessourceCard>(r1), std::make_unique<RessourceCard>(r2)},
                cardsGolden{std::make_unique<GoldenCard>(g1), std::make_unique<GoldenCard>(g2)},
                ressources(&r),
                golden(&g) {}

            /**
             * Rattache le marché aux piles données, par exemple après un déplacement de Game.
             * @param r Pile Ressource à utiliser pour remplir le marché.
             * @param g Pile Dorée à utiliser pour remplir le marché.
             */
            void rebindPiles(Pile& r, Pile& g);

            /**
             * Remplit les emplacements vides depuis les piles associées.
             * @return Aucun; les emplacements restent vides si leur pile est épuisée.
             * @throws std::logic_error si une pile contient une carte d'un type inattendu.
             */
            void initializeMarket();

            /**
             * Retourne en lecture seule une carte Ressource visible du marché.
             * @param slot Indice de l'emplacement, de 0 à 1.
             * @return Un pointeur vers une carte non modifiable, ou nullptr si l'emplacement est invalide ou vide.
             */
            const RessourceCard* getVisibleRessourceCard(std::size_t slot) const;

            /**
             * Retourne en lecture seule une carte Dorée visible du marché.
             * @param slot Indice de l'emplacement, de 0 à 1.
             * @return Un pointeur vers une carte non modifiable, ou nullptr si l'emplacement est invalide ou vide.
             */
            const GoldenCard* getVisibleGoldenCard(std::size_t slot) const;
            /*
                TO DO : Thessa
                Les références de Piles permettent d'accéder aux deux piles qui sont sensé remplir les tableaux :
                    cardsRessource
                    cardsGolden
                Il faut que le joueur passé en paramètre récupérer une carte qu'il choisi
                Puis remettre une carte de la Pile associé (si il en reste dans la pile)
            */

            bool takeRessourceCard(std::size_t slot, Player& player);
            bool takeGoldenCard(std::size_t slot, Player& player);

            QJsonObject toJson() const;
            static Shop fromJson(const QJsonObject json, Pile& ressource, Pile& dorure);

    };
}
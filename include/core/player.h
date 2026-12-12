#pragma once
#include <vector>
#include "card.h"
#include "board.h"
#include <string>
#include <memory>
#include "utils.h"

namespace Core {

    class Player {
        private:
            vector<Card*> hand;
            ObjectiveCard* secretObjective;
            Board board;
            unsigned int score;
            string name;
            Utils::Phase phase;
            bool human;
        public:

            Player(const string& n): human(true),hand(),secretObjective(nullptr),board(),score(0),name(n),phase(Utils::Phase::ChoseObjectif) {}
            Player(const string& n, bool ishuman): human(ishuman),hand(),secretObjective(nullptr),board(),score(0),name(n),phase(Utils::Phase::Drawing) {}

            void setBoard(const Board& b){board = b;}
            Board& getBoard(){return board;}
            void addScore(unsigned int s){score += s;}
            const string& getName() const { return name; }
            unsigned int getScore() const { return score; }
            const vector<Card*>& getHand() const { return hand; }
            Card* getCardAtIndex(unsigned int index) const;
            unsigned int getHandCount() const {return hand.size();}
            void addCardToHand(const Card& c) { hand.push_back(c.clone());}

            bool isAI(){return !human;}

            void switchPhase(Utils::Phase p) {phase = p;}
            Utils::Phase getPhase() const {return phase;}

            /**
             * Pioche la carte au sommet de la pile et l'ajoute une seule fois à la main.
             * @param p Pile depuis laquelle la carte est piochée.
             * @return true si la carte a été ajoutée à la main et retirée de la pile;
             *         false si la pile est vide.
             * @details La copie est ajoutée avant le retrait de la pile afin qu'une exception
             *          pendant la copie ou l'ajout ne fasse pas perdre la carte source.
             */
            bool drawCardFromPile(Pile& p);
            /**
             * Pose sur le plateau la carte de la main identifiée par le nom de c.
             * @param c Carte dont le nom identifie la carte sélectionnée.
             * @param pos Position où la carte doit être ajoutée.
             * @return true si l'insertion et le retrait de la main réussissent.
             * @return false si la carte est absente ou ambiguë, ou si la position est occupée.
             * @details En cas de succès, la carte est clonée sur le plateau puis retirée de la main.
             */
            bool playCardToBoard(RessourceCard& c, Vector2i pos);

            /**
             * Retire de la main l'unique carte identifiée par son nom.
             * @param name Nom servant à identifier la carte.
             * @return true si une carte correspondante a été retirée, false si elle est absente ou ambiguë.
             * @details La carte retirée est détruite et son pointeur est supprimé de la main.
             */
            bool removeCardFromHand(const string& name);
            void setSecretObjective(ObjectiveCard& oc);
            ObjectiveCard& getSecretObjective(){
                if(secretObjective == nullptr){
                    throw std::logic_error("Aucun objectif secret attribué.");
                }

                return *secretObjective;
            }

            bool hasSecretObjective(){
                if(secretObjective == nullptr){
                    return false;
                }
                return true;
            }

            bool operator==(const Player& other);

            QJsonObject toJson() const;
            static Player fromJson(const QJsonObject json);
    };
}
#pragma once
// Hierarchie des cartes, piles et acces a la base JSON.
#include "utils.h"
#include "face.h"
#include <string>
#include <vector>
#include <QJsonObject>
#include <memory>

using namespace Utils;
using namespace std;

namespace Core {

    /*! \class Card
        \author <Thomas El Haj Hussein>
        \brief A class that represent the card logic
        
        A base class used for more specifics cards class.
    */
    // Base polymorphique commune à toutes les cartes.
    class Card {
        protected:
            QString name;
        private:
            size_t id;
            static size_t amount;
        public:
            Card(const QString& n) : name(n) {
                id = amount;
                amount += 1;
            }
            Card() {
                id = amount;
                amount += 1;
            }
            const QString& getName() const {return name;}
            // Destruction virtuelle pour supprimer correctement les classes dérivées.
            virtual ~Card() = default;
            virtual QJsonObject toJson() const;
            static Card fromJson(const QJsonObject &json);
            virtual Card* clone() const;
    };
    /*! \class RessourceCard
        \author <Thomas El Haj Hussein>
        \brief A specialized Card class that represent a Card from the Ressource pile
        
        \param domaine a domaine linked to the card.
        \param faces a table of [2] entries that represent both faces.
    */
    // Carte jouable sur un plateau, avec deux faces possibles.
    class RessourceCard : public Card {
        protected:
            Domaine domaine;
            Face faces[2];
            unsigned int visibleFaceIndex = 0;
        public:
            RessourceCard(const QString& n, const Domaine& d, const Face& r) : Card(n), domaine(d) {
                faces[0] = r;
            };
            RessourceCard() : Card() {};
            const Domaine& getDomaine() const { return domaine;}
            const Face& getFace(unsigned int i=0) const;
            Face& getFaceMutable(unsigned int i=0);
            // Retourne la face actuellement visible sur le plateau.
            virtual const Face& getVisibleFace() const {return faces[visibleFaceIndex];}
            virtual Face& getVisibleFaceMutable();
            // Fixe la face visible choisie lors de la pose.
            void setVisibleFace(unsigned int i);
            QJsonObject toJson() const override;
            static RessourceCard fromJson(const QJsonObject &json);
            RessourceCard* clone() const override;
    };

    class GoldenCard : public RessourceCard {
        private:
            std::unique_ptr<Face> goldenFace;
        public:
            GoldenCard() = default;
            GoldenCard(const QString& name, const Domaine& domaine, const Face& face);
            GoldenCard(const GoldenCard& other);
            const Face& getFace(unsigned int i=0) const;
            const Face& getVisibleFace() const override;
            Face& getVisibleFaceMutable() override;
            GoldenCard* clone() const override;
    };

    class ObjectiveCard : public Card {
        public:
            ObjectiveCard() = default;
            ObjectiveCard(const QString& name);
            ObjectiveCard* clone() const override;
    };

    class Pile {
        private:
            std::vector<std::unique_ptr<Card>> cards;
        public:
            Pile();
            Pile(Utils::CardType cardType);
            std::unique_ptr<Card> PickCard();
            Card& ShowTopCard();
            unsigned int getCount() const;
            bool isEmpty() const;
            void addCard(const Card& card);
            void clear();
    };
}

namespace Loader {

    class CardDatabase {
        private:
            vector<Core::Card*> baseCards;
            vector<Core::RessourceCard*> ressourceCards;

            static CardDatabase* instance;
            CardDatabase();
            ~CardDatabase() {};
            CardDatabase(const CardDatabase&) = delete;
            CardDatabase& operator=(const CardDatabase&) = delete;
        public:
            static CardDatabase* getInstance();
    };

}
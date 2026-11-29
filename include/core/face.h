#pragma once
// Geometrie des faces, coins visibles et conditions de pose.
#include <map>
#include "utils.h"
#include <QJsonObject>
#include <QJsonArray>
#include <memory>

using namespace std;

namespace Core {
    class Board;
    /*! \class Face
        \author <Thomas El Haj Hussein>
        \brief A class that represent the face of a Card Ressource and below classes

        Does have borders and may have a score
    */
    // Décrit les coins, ressources visibles et points imprimés d'une face.
    class Face {
        private:
            map<Utils::SlotPosition,Utils::Ressource> borders;
            unsigned int score;
            vector<Utils::SlotPosition> neighbours;
        public:
            Face(){};
            Face(unsigned int s) : score(s){};
            const int getScore() const {return score;}
            const map<Utils::SlotPosition,Utils::Ressource>& getBorders() const {return borders;}
            void AddSlot(Utils::SlotPosition sp, Utils::Ressource r);
            // ajouté pour le controller
            bool isBorderVisible(Utils::SlotPosition position) const;
            // ajouté pour le controller
            void markBorderCovered(Utils::SlotPosition position);
            // ajouté pour le controller
            unsigned int getImmediateScore() const;
            // ajouté pour le controller
            unsigned int getRessourceCount(Utils::Ressource ressource) const;
            // ajouté pour le controller
            virtual bool isPlayable(class Board& board) const;
            virtual std::unique_ptr<Face> clone() const;
            QJsonObject toJson() const;
            static Face fromJson(const QJsonObject &json);
        };

    // Face dorée dont les ressources sont nécessaires avant la pose.
    class FaceWithCondition : public Face {
        private:
            map<Utils::Ressource, unsigned int> conditions;
        public:
            FaceWithCondition() = default;
            FaceWithCondition(unsigned int score);
            // ajouté pour le controller
            void AddCondition(unsigned int quantity, Utils::Ressource ressource);
            // ajouté pour le controller
            bool isPlayable(Board& board) const override;
            // Copie polymorphique conservant les conditions.
            std::unique_ptr<Face> clone() const override;
    };
}
#pragma once
#include <map>
#include <memory>
#include "utils.h"
#include <vector>
#include <QJsonObject>

namespace Core{

    class Board;


    /* 
        @class ScoreCondition
        Class pour marquer des points de base
        Son utilisation, via getScorePoints() pour récupérer simplement le score.
        Poser la face revient à gagner les points affichés dessus
    */
    class ScoreCondition{
        protected:
            unsigned int score;
        public:
            virtual ~ScoreCondition(){};
            ScoreCondition(unsigned int s) : score(s) {};
            ScoreCondition& operator=(unsigned int i){
                this->score = i;
                return *this;
            };

            void setScore(unsigned int i){score = i;}
            unsigned int getScore() const {return score;}

            virtual unsigned int getScorePoints() const {return score;}
            virtual unsigned int getScorePoints(Board& p){return score;}

            virtual QJsonObject toJson() const;
            static std::shared_ptr<ScoreCondition> fromJson(const QJsonObject &json);

            virtual std::shared_ptr<ScoreCondition> clone() const {
                return std::make_shared<ScoreCondition>(*this);
            }
    };

    /*
        Class dérivée (enfant) de ScoreCondition
        Calcul le score selon un objet
    */
    class ScoreConditionWithObject : public ScoreCondition {
        protected:
            Utils::Ressource obj;
        public:
            ScoreConditionWithObject(unsigned int s, Utils::Ressource r) : ScoreCondition(s), obj(r) {};
            Utils::Ressource getObj() const {return obj;}
            unsigned int getScorePoints(Board& p) override;

            QJsonObject toJson() const override;
            static ScoreConditionWithObject fromJson(const QJsonObject &json);

            std::shared_ptr<ScoreCondition> clone() const override {
                return std::make_shared<ScoreConditionWithObject>(*this);
            }
    };

    /*
        La class derivée de ScoreCondition, elle utilise une composition avec un vecteur de ScoreConditionWithObject
        Cela évite de réecrire beaucoup de code
        Il faut lui passer une référence d'un vector créer préalablement
    */

    class ScoreConditionWithDifferentsObject : public ScoreCondition {
        private:
            std::vector<ScoreConditionWithObject> objects;
        public:
            ScoreConditionWithDifferentsObject(unsigned int s, std::vector<ScoreConditionWithObject>& objs) : ScoreCondition(s), objects(objs) {};
            const std::vector<ScoreConditionWithObject>& getObjects() const {return objects;}
            unsigned int getScorePoints(Board& p) override;

            QJsonObject toJson() const override;
            static ScoreConditionWithDifferentsObject fromJson(const QJsonObject &json);

            std::shared_ptr<ScoreCondition> clone() const override {
                return std::make_shared<ScoreConditionWithDifferentsObject>(*this);
            }
    };

    /*
        Class derivée de ScoreConditionWithObject
    */
    class ScoreConditionWithMultipleObject : public ScoreConditionWithObject {
        private:
            unsigned int number;
        public:
            ScoreConditionWithMultipleObject(unsigned int s, Utils::Ressource r, unsigned int n) : ScoreConditionWithObject(s,r), number(n){};
            unsigned int getNumber() const {return number;}
            unsigned int getScorePoints(Board& p) override;

            QJsonObject toJson() const override;
            static ScoreConditionWithMultipleObject fromJson(const QJsonObject &json);

            std::shared_ptr<ScoreCondition> clone() const override {
                return std::make_shared<ScoreConditionWithMultipleObject>(*this);
            }
        };

    class ScoreConditionWithPattern : public ScoreCondition {
        private:
            std::map<Utils::Vector2i,Utils::Domaine> pattern;
        public:
            ScoreConditionWithPattern(unsigned int s) : ScoreCondition(s){};
            unsigned int getScorePoints(Board& p) override;
            const std::map<Utils::Vector2i,Utils::Domaine>& getPattern() const {return pattern;}
            void AddElementToPattern(Utils::Domaine domaine, Utils::Vector2i relativePosition);

            QJsonObject toJson() const override;
            static ScoreConditionWithPattern fromJson(const QJsonObject &json);

            std::shared_ptr<ScoreCondition> clone() const override {
                return std::make_shared<ScoreConditionWithPattern>(*this);
            }
            Utils::Domaine getDominantDomaine() const;
    };

    class ScoreConditionWithBorder : public ScoreCondition {
        private:
            Utils::Vector2i futurePosition;
        public:
            ScoreConditionWithBorder(unsigned int s) : ScoreCondition(s){futurePosition = {0,0};};
            unsigned int getScorePoints(Board& p) override;
            void setFuturePosition(Utils::Vector2i pos){futurePosition = pos;}

            QJsonObject toJson() const override;
            static ScoreConditionWithBorder fromJson(const QJsonObject &json);

            std::shared_ptr<ScoreCondition> clone() const override {
                return std::make_shared<ScoreConditionWithBorder>(*this);
            }
    };
}
#include "face.h"
#include "board.h"
#include <algorithm>
#include <memory>

using namespace Core;

std::unique_ptr<Face> Face::clone() const {
    return std::make_unique<Face>(*this);
}

// Conserve les conditions propres à une FaceWithCondition lors d'un clone.
std::unique_ptr<Face> FaceWithCondition::clone() const {
    return std::make_unique<FaceWithCondition>(*this);
}

void Face::AddSlot(Utils::SlotPosition sp, Utils::Ressource r) {
    if(borders.find(sp) != borders.end())
    {
        throw "ERROR";
    }
    this->borders[sp] = r;
}

// ajouté pour le controller
bool Face::isBorderVisible(Utils::SlotPosition position) const {
    if(borders.find(position) == borders.end()){
        return false;
    }
    return std::find(neighbours.begin(), neighbours.end(), position) == neighbours.end();
}

// ajouté pour le controller
void Face::markBorderCovered(Utils::SlotPosition position) {
    if(std::find(neighbours.begin(), neighbours.end(), position) == neighbours.end()){
        neighbours.push_back(position);
    }
}

// ajouté pour le controller
unsigned int Face::getImmediateScore() const {
    return score;
}

// ajouté pour le controller
unsigned int Face::getRessourceCount(Utils::Ressource ressource) const {
    unsigned int count = 0;
    for(const auto& border : borders){
        if(border.second == ressource &&
           std::find(neighbours.begin(), neighbours.end(), border.first) == neighbours.end()){
            ++count;
        }
    }
    return count;
}

// ajouté pour le controller
bool Face::isPlayable(Board& board) const {
    (void)board;
    return true;
}

// ajouté pour le controller
FaceWithCondition::FaceWithCondition(unsigned int score) : Face(score) {}

// ajouté pour le controller
void FaceWithCondition::AddCondition(unsigned int quantity, Utils::Ressource ressource) {
    conditions[ressource] = quantity;
}

// ajouté pour le controller
bool FaceWithCondition::isPlayable(Board& board) const {
    for(const auto& condition : conditions){
        if(board.getRessourceCount(condition.first) < condition.second){
            return false;
        }
    }
    return true;
}

QJsonObject Face::toJson() const {
    QJsonObject json;
    json["score"] = static_cast<int>(score);

    QJsonObject bordersJson;
    
    for (auto it = getBorders().begin(); it != getBorders().end(); ++it) {
        QString keyStr = QString::number(static_cast<int>(it->first)); 
        int valueInt = static_cast<int>(it->second);
        bordersJson.insert(keyStr, valueInt);
    }

    json["borders"] = bordersJson;

    return json;
}

Face Face::fromJson(const QJsonObject& json) {
    Face face;

    if (json.contains("score") && json["score"].isDouble()) {
        face.score = json["score"].toInt();
    }

    const QJsonValue bordersValue = json.value("borders");
    if (bordersValue.isObject()) {
        const QJsonObject bordersJson = bordersValue.toObject();
        for (auto it = bordersJson.begin(); it != bordersJson.end(); ++it) {
            auto position = static_cast<Utils::SlotPosition>(it.key().toInt());
            auto ressource = static_cast<Utils::Ressource>(it.value().toInt());
            face.AddSlot(position, ressource);
        }
    }
    
    return face;
}
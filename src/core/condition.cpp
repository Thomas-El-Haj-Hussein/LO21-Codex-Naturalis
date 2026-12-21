#include "condition.h"
#include "board.h"
#include <algorithm>
#include <QJsonArray>

using namespace Core;

unsigned int ScoreConditionWithObject::getScorePoints(Board& p){
    /*
        TO DO :
            Parcourir le plateau (board) du joueur (player) p, afin de récupérer tous les objets == obj
            Retourner score * nbrObjet
    */
    return score * p.getRessourceCount(obj);
}

unsigned int ScoreConditionWithMultipleObject::getScorePoints(Board& p){
    /*
        TO DO :
            Parcourir le plateau (board) du joueur (player) p, afin de récupérer tous les objets
            Utiliser la division entière cette fois ci du nbrObjet avec number qui représente le nombre
            de cet objet nécessaire à l'obtention de ces points
            Retourner score * (nbrObjet / number)
    */
    unsigned int nbr = p.getRessourceCount(obj) / number;
    return score * nbr;
}

unsigned int ScoreConditionWithDifferentsObject::getScorePoints(Board& p){
    if(objects.empty()){
        return 0;
    }
    unsigned int total = objects[0].getScorePoints(p);
    for(size_t i = 1; i < objects.size(); i++){
        total = std::min(total, objects[i].getScorePoints(p));
    }
    return total;
}

unsigned int ScoreConditionWithPattern::getScorePoints(Board& p){
    /*
        TO DO :
            Rappel un pattern est une disposition de carte de couleur(domaine) et de position particulière
            Parcourir le plateau (board) du joueur (player) p, afin de regarder si le pattern de pose existe
            Retourner score * nbrPattern
    */
    

    return score;
}

unsigned int ScoreConditionWithBorder::getScorePoints(Board& p){
    /*
        TO DO :
            IMPORTANT VERIFIER SI LA POS EST POSSIBLE
            Définir le membre futurePosition avec la position où la carte souhaite posé
                car il faut compter le nombre de coins des (0 à 4) cartes autours qui seront offusquer  

            Retourner score * nbrCoinOffusquer lors de la pose (donc les Neightboors)
    */
    unsigned int total = 0;

    if(p.doesCardExist({futurePosition.x + 1, futurePosition.y + 1})){
        total++;
    }

    if(p.doesCardExist({futurePosition.x - 1, futurePosition.y - 1})){
        total++;
    }

    if(p.doesCardExist({futurePosition.x + 1, futurePosition.y - 1})){
        total++;
    }

    if(p.doesCardExist({futurePosition.x - 1, futurePosition.y + 1})){
        total++;
    }
    
    return score * total;
}

Utils::Domaine ScoreConditionWithPattern::getDominantDomaine() const {
    if (pattern.empty()) {
        return Utils::Domaine::None;
    }
    std::map<Utils::Domaine, unsigned int> counts; //dictionnaire des occurences des domaine dans le pattern
    for (auto it = pattern.begin(); it != pattern.end(); ++it) {
        ++counts[it->second];
    }
    Utils::Domaine dominant = pattern.begin()->second;
    unsigned int maxCount = 0;

    for (auto it = counts.begin(); it != counts.end(); ++it) {
        if (it->second > maxCount) {
            maxCount = it->second;
            dominant = it->first;
        }
    }

    return dominant;
}


void ScoreConditionWithPattern::AddElementToPattern(Utils::Domaine domaine, Utils::Vector2i relativePosition){
    /*
        TO DO :
            Ajouter un élément au pattern (pour se familiariser avec les maps)
            Bien penser avec l'itérator à utiliser it->first (key), et it->second (value)
    */
    if(pattern.find(relativePosition) == pattern.end()){
        pattern[relativePosition] = domaine;
    }
    else{
        throw "Error";
    }
}

QJsonObject ScoreCondition::toJson() const{
    QJsonObject json;
    json["score"] = (int)score;

    return json;
}

std::shared_ptr<ScoreCondition> ScoreCondition::fromJson(const QJsonObject &json){
    // Check if contains obj, in that case it's a ScoreConditionObject
    if(json.contains("pattern")){
        return std::make_shared<ScoreConditionWithPattern>(ScoreConditionWithPattern::fromJson(json));
    }
    if(json.contains("quantity")){
        return std::make_shared<ScoreConditionWithMultipleObject>(ScoreConditionWithMultipleObject::fromJson(json));
    }
    if(json.contains("objects")){
        return std::make_shared<ScoreConditionWithDifferentsObject>(ScoreConditionWithDifferentsObject::fromJson(json));
    }
    if (json.contains("obj")) {
        return std::make_shared<ScoreConditionWithObject>(ScoreConditionWithObject::fromJson(json));
    }
    if(json.contains("onBorder")){
        return std::make_shared<ScoreConditionWithBorder>(ScoreConditionWithBorder::fromJson(json));
    }

    return std::make_shared<ScoreCondition>(
        static_cast<unsigned int>(json["score"].toInt())
    );
}

QJsonObject ScoreConditionWithObject::toJson() const{
    QJsonObject json = ScoreCondition::toJson();
    json["obj"] = static_cast<int>(obj);
    return json;
}

ScoreConditionWithObject ScoreConditionWithObject::fromJson(const QJsonObject &json){
    ScoreConditionWithObject sc(
        static_cast<unsigned int>(json["score"].toInt()),
        static_cast<Utils::Ressource>(json["obj"].toInt())
    );

    return sc;
}

QJsonObject ScoreConditionWithDifferentsObject::toJson() const {
    QJsonObject json = ScoreCondition::toJson();

    QJsonArray objectsJson;
    for(const ScoreConditionWithObject& o : objects){
        objectsJson.append(o.toJson());
    }
    json["objects"] = objectsJson;
    return json;
}

ScoreConditionWithDifferentsObject ScoreConditionWithDifferentsObject::fromJson(const QJsonObject &json){
    std::vector<ScoreConditionWithObject> objs;
    const QJsonArray objectsJson = json.value("objects").toArray();
    for(const QJsonValue& v : objectsJson){
        objs.push_back(ScoreConditionWithObject::fromJson(v.toObject()));
    }

    ScoreConditionWithDifferentsObject sc(
        static_cast<unsigned int>(json["score"].toInt()),
        objs
    );
    return sc;
}

QJsonObject ScoreConditionWithMultipleObject::toJson() const {
    QJsonObject json = ScoreConditionWithObject::toJson();
    json["quantity"] = static_cast<int>(number);
    return json;
}

ScoreConditionWithMultipleObject ScoreConditionWithMultipleObject::fromJson(const QJsonObject &json){
    ScoreConditionWithMultipleObject sc(
        static_cast<unsigned int>(json["score"].toInt()),
        static_cast<Utils::Ressource>(json["obj"].toInt()),
        static_cast<unsigned int>(json["quantity"].toInt())
    );

    return sc;
}

QJsonObject ScoreConditionWithPattern::toJson() const {
    QJsonObject json = ScoreCondition::toJson();
    
    QJsonObject patternJson;
    
    for (auto it = pattern.begin(); it != pattern.end(); ++it) {
        // Thanks to https://stackoverflow.com/questions/4338067/convert-stdstring-to-qstring
        QString keyStr = QString::fromStdString(it->first.toString());
        int valueInt = static_cast<int>(it->second);
        patternJson.insert(keyStr, valueInt);
    }

    json["pattern"] = patternJson;
    return json;
}

ScoreConditionWithPattern ScoreConditionWithPattern::fromJson(const QJsonObject &json){
    using std::map;
    map<Utils::Vector2i,Utils::Domaine> mapPattern = map<Utils::Vector2i,Utils::Domaine>();

    const QJsonValue patternJson = json.value("pattern");
    if (patternJson.isObject()) {
        const QJsonObject patternObj = patternJson.toObject();
        for (auto it = patternObj.begin(); it != patternObj.end(); ++it) {
            QStringList coords = it.key().split(',');
            Utils::Vector2i position{coords[0].toInt(), coords[1].toInt()};
            auto domaine = static_cast<Utils::Domaine>(it.value().toInt());
            mapPattern.insert({position, domaine});
        }
    }
    ScoreConditionWithPattern sc(static_cast<unsigned int>(json["score"].toInt()));
    sc.pattern = mapPattern;
    return sc;
}

QJsonObject ScoreConditionWithBorder::toJson() const {
    QJsonObject json = ScoreCondition::toJson();
    json["onBorder"] = true;
    return json;
}

ScoreConditionWithBorder ScoreConditionWithBorder::fromJson(const QJsonObject &json){
    if(json["onBorder"].toBool()){
        ScoreConditionWithBorder sc(
            static_cast<unsigned int>(json["score"].toInt())
        );
        return sc;
    }
    throw "Error";
}
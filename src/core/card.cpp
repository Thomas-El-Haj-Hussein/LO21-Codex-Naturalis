#include "card.h"
#include "json.h"
#include <QDir>

#include <algorithm>
#include <random>

using namespace Core;

Loader::CardDatabase* Loader::CardDatabase::instance = nullptr;

const Face& Core::RessourceCard::getFace(unsigned int i) const {
    if(i>1 || i<0){
        throw "ERROR";
    }
    else{
        if(i==0){
            return *recto;
        }
        else{
            return *verso;
        }
    }
}

void Core::RessourceCard::setFace(const Face& face, unsigned int i) {
    auto copy = face.clone();

    if (i == 0) {
        recto = std::move(copy);
    } else if (i == 1) {
        verso = std::move(copy);
    } else {
        throw std::out_of_range("Indice de face invalide");
    }
}
QJsonObject Card::toJson() const{
    QJsonObject json;
    json["name"] = name;
    return json;
}

QJsonObject RessourceCard::toJson() const{
    QJsonObject json = Card::toJson();
    json["domaine"] = static_cast<int>(domaine);
    json["recto"] = getFace(0).toJson();
    if(verso != nullptr){
        json["verso"] = getFace(1).toJson();
    }
    return json;
}

RessourceCard RessourceCard::fromJson(const QJsonObject &json){
    RessourceCard card;

    if(json.contains("name") && json["name"].isString()){
        card.name = json["name"].toString();
    }

    if(json.contains("domaine")){
        card.domaine = static_cast<Utils::Domaine>(json["domaine"].toInt());
    }

    QJsonValue faceJson = json.value("recto");
    if (!faceJson.isObject()) {
        faceJson = json.value("face");
    }
    if (faceJson.isObject()) {
        card.recto = std::make_unique<Face>(Face::fromJson(faceJson.toObject()));
    }

    QJsonValue versoJson = json.value("verso");
    if (!versoJson.isObject()) {
        versoJson = json.value("face");
    }

    if (versoJson.isObject()) {
        card.verso = std::make_unique<Face>(Face::fromJson(versoJson.toObject()));
    }
    
    return card;
}

QJsonObject GoldenCard::toJson() const{
    QJsonObject json = Card::toJson();
    json["domaine"] = static_cast<int>(domaine);
    json["recto"] = getFace(0).toJson();
    return json;
}

GoldenCard GoldenCard::fromJson(const QJsonObject &json){
    GoldenCard card;

    if(json.contains("name") && json["name"].isString()){
        card.name = json["name"].toString();
    }

    if(json.contains("domaine")){
        card.domaine = static_cast<Utils::Domaine>(json["domaine"].toInt());
    }

    QJsonValue faceJson = json.value("recto");
    if (!faceJson.isObject()) {
        faceJson = json.value("face");
    }
    if (faceJson.isObject()) {
        card.recto = std::make_unique<FaceWithCondition>(FaceWithCondition::fromJson(faceJson.toObject()));
        card.SetupAutoVerso();
    }
    
    return card;
}

QJsonObject ObjectiveCard::toJson() const{
    QJsonObject json = Card::toJson();
    json["objective"] = scoreCondition->toJson();
    return json;
}
ObjectiveCard ObjectiveCard::fromJson(const QJsonObject &json){
    // Maybe need to clone here ?
    ObjectiveCard card(json["name"].toString(),*ScoreCondition::fromJson(json["objective"].toObject()).get());
    return card;
}

void Core::RessourceCard::SetupAutoVerso(){
    verso = std::make_unique<Face>();

    verso->AddSlot(Utils::SlotPosition::TopLeft, Utils::Ressource::Empty);
    verso->AddSlot(Utils::SlotPosition::TopRight, Utils::Ressource::Empty);
    verso->AddSlot(Utils::SlotPosition::BottomLeft, Utils::Ressource::Empty);
    verso->AddSlot(Utils::SlotPosition::BottomRight, Utils::Ressource::Empty);
    
    if(domaine == Utils::Domaine::Animal){
        verso->AddSlot(Utils::SlotPosition::Center, Utils::Ressource::Animal);
    }
    else if(domaine == Utils::Domaine::Champignon){
        verso->AddSlot(Utils::SlotPosition::Center, Utils::Ressource::Champignon);
    }
    else if(domaine == Utils::Domaine::Insecte){
        verso->AddSlot(Utils::SlotPosition::Center, Utils::Ressource::Insecte);
    }
    else if(domaine == Utils::Domaine::Vegetal){
        verso->AddSlot(Utils::SlotPosition::Center, Utils::Ressource::Vegetal);
    }
}

void Core::RessourceCard::Flip(){
    rectoVisible = !rectoVisible;
}

Face& Core::RessourceCard::getVisibleFace() const {
    auto& face = rectoVisible ? recto : verso;
    if (!face) {
        throw std::logic_error("Face visible non initialisée");
    }
    return *face;
}

Loader::CardDatabase::CardDatabase(){
    const QString pathRessources = "ressources";
    const QDir directoryRessource(QDir(Json::JsonHandler::GetAssetsDirectory())
        .filePath(pathRessources));
    for (const QFileInfo& file : directoryRessource.entryInfoList({"*.json"}, QDir::Files)) {
        const QString name = file.completeBaseName();
        auto card = Json::JsonHandler::getInstance()->ReadCard(name, pathRessources);
        ressourceCards.push_back(static_cast<Core::RessourceCard*>(card));
    }

    const QString pathGolden = "dorure";
    const QDir directoryGolden(QDir(Json::JsonHandler::GetAssetsDirectory())
        .filePath(pathGolden));
    for (const QFileInfo& file : directoryGolden.entryInfoList({"*.json"}, QDir::Files)) {
        const QString name = file.completeBaseName();
        auto card = Json::JsonHandler::getInstance()->ReadCard(name, pathGolden);
        goldenCards.push_back(static_cast<Core::GoldenCard*>(card));
    }

    const QString pathObjectives = "objectives";
    const QDir directoryObjectives(QDir(Json::JsonHandler::GetAssetsDirectory())
        .filePath(pathObjectives));
    for (const QFileInfo& file : directoryObjectives.entryInfoList({"*.json"}, QDir::Files)) {
        const QString name = file.completeBaseName();
        auto card = Json::JsonHandler::getInstance()->ReadCard(name, pathObjectives);
        objectiveCards.push_back(static_cast<Core::ObjectiveCard*>(card));
    }

    const QString pathBases = "starter";
    const QDir directoryBase(QDir(Json::JsonHandler::GetAssetsDirectory())
        .filePath(pathBases));
    for (const QFileInfo& file : directoryBase.entryInfoList({"*.json"}, QDir::Files)) {
        const QString name = file.completeBaseName();
        auto card = Json::JsonHandler::getInstance()->ReadCard(name, pathBases);
        baseCards.push_back(static_cast<Core::RessourceCard*>(card));
    }
}

Loader::CardDatabase* Loader::CardDatabase::getInstance(){
    if(instance){
        return instance;
    }

    instance = new CardDatabase();
    return instance;
}

vector<Core::Card*> Loader::CardDatabase::getCards(CardType ct) const {
    if(ct == Utils::CardType::Ressource){
        return vector<Core::Card*>(ressourceCards.begin(),ressourceCards.end());
    }
    else if(ct == Utils::CardType::Golden){
        return vector<Core::Card*>(goldenCards.begin(),goldenCards.end());
    }
    else if(ct == Utils::CardType::Goal){
        return vector<Core::Card*>(objectiveCards.begin(),objectiveCards.end());
    }
    else if(ct == Utils::CardType::Base){
        return vector<Core::Card*>(baseCards.begin(),baseCards.end());
    }
    throw "Erreur";
}

Core::Pile::Pile(CardType ct){
    auto sourceCards = Loader::CardDatabase::getInstance()->getCards(ct);

    for(const Core::Card* card : sourceCards){
        if(ct == Utils::CardType::Ressource){
            const auto* resourceCard = dynamic_cast<const RessourceCard*>(card);
            cards.push_back(std::make_unique<RessourceCard>(*resourceCard));
        }
        else if(ct == Utils::CardType::Golden){
            const auto* goldenCard = dynamic_cast<const GoldenCard*>(card);
            cards.push_back(std::make_unique<GoldenCard>(*goldenCard));
        }
        else if(ct == Utils::CardType::Goal){
            const auto* objectiveCard = dynamic_cast<const ObjectiveCard*>(card);
            cards.push_back(std::make_unique<ObjectiveCard>(*objectiveCard));
        }
        else if(ct == Utils::CardType::Base){
            const auto* resourceCard = dynamic_cast<const RessourceCard*>(card);
            cards.push_back(std::make_unique<RessourceCard>(*resourceCard));
        }
        else{
            throw "Erreur";
        }
    }
}

std::unique_ptr<Card> Pile::PickCard(){
    if(cards.empty()){
        return nullptr;
    }
    auto c = std::move(cards.back());
    cards.pop_back();
    return c;
}

Card& Pile::ShowTopCard(){
    if(isEmpty()){
        throw std::logic_error("La pile est vide.");
    }
    return *(cards.back()).get();
}

void Pile::shuffle(){
    std::random_device randomDevice;
    std::mt19937 rng(randomDevice());
    std::shuffle(std::begin(cards), std::end(cards), rng);
}
// retourner une carte sous la pile
void Pile::addCardToBottom(std::unique_ptr<Card> card){
    if(!card){
        throw std::invalid_argument("Impossible d'ajouter une carte nulle dans la pile.");
    }

    cards.insert(cards.begin(), std::move(card));
}

unsigned int Pile::getCount(){
    return cards.size();
}

void Pile::removeCardByName(QString name){
    auto search = cards.end();
    for(auto it = cards.begin(); it != cards.end(); it++)
    {
        if(it->get()->getName() == name){
            search = it;
        }
    }
    if(search != cards.end()){
        cards.erase(search);
    }
}

RessourceCard RessourceCard::createBlankCard(Utils::Ressource r, const QString& name){
    Core::Face recto(0);
    Core::Face verso(0);
    recto.AddSlot(Utils::SlotPosition::Center,r);
    verso.AddSlot(Utils::SlotPosition::Center,r);
    return RessourceCard(name,Domaine::None,recto,verso);
}

QJsonObject Pile::toJson() const{
    QJsonObject json;
    QJsonObject qcards;
    unsigned int i = 0;

    json["type"] = cards.begin()->get()->toJson()["type"]; // Not proud of this, to much hardcoded value, Utils should be improved

    for(auto it = cards.begin(); it != cards.end(); it++){
        qcards.insert(QString::number(i),it->get()->toJson());
        i++;
    }
    json["cards"] = qcards;
    return json;
}

Pile Pile::fromJson(const QJsonObject &json, Utils::CardType ct){
    Pile p;
    for(auto it = json.begin(); it != json.end(); it++){
        if(ct == Utils::CardType::Base || ct == Utils::CardType::Ressource){
            RessourceCard r = RessourceCard::fromJson(it.value().toObject());
            p.addCard(r);
        }
        else if(ct == Utils::CardType::Golden){
            GoldenCard g = GoldenCard::fromJson(it.value().toObject());
            p.addCard(g);
        }
        else if(ct == Utils::CardType::Goal){
            ObjectiveCard o = ObjectiveCard::fromJson(it.value().toObject());
            p.addCard(o);
        }
    }

    return p;
}
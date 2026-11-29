#include "card.h"
#include "json.h"
#include <QDir>
#include <stdexcept>

using namespace Core;

size_t Core::Card::amount = 0;
Loader::CardDatabase* Loader::CardDatabase::instance = nullptr;

// Clone une carte de base sans dépendre du type concret.
Card* Card::clone() const {
    return new Card(*this);
}

// Clone une carte ressource en conservant ses deux faces.
RessourceCard* RessourceCard::clone() const {
    return new RessourceCard(*this);
}

GoldenCard::GoldenCard(const QString& name, const Domaine& domaine, const Face& face)
    : RessourceCard(name, domaine, face),
      goldenFace(face.clone()) {
}

GoldenCard::GoldenCard(const GoldenCard& other)
    : RessourceCard(other),
      goldenFace(other.goldenFace ? other.goldenFace->clone() : nullptr) {
}

const Face& GoldenCard::getFace(unsigned int i) const {
    if(i == 0){
        return RessourceCard::getFace(i);
    }
    return *goldenFace;
}

const Face& GoldenCard::getVisibleFace() const {
    if(goldenFace){
        return *goldenFace;
    }
    return RessourceCard::getVisibleFace();
}

Face& GoldenCard::getVisibleFaceMutable() {
    if(goldenFace){
        return *goldenFace;
    }
    return RessourceCard::getVisibleFaceMutable();
}

GoldenCard* GoldenCard::clone() const {
    return new GoldenCard(*this);
}

ObjectiveCard::ObjectiveCard(const QString& name) : Card(name) {}

ObjectiveCard* ObjectiveCard::clone() const {
    return new ObjectiveCard(*this);
}

Pile::Pile() {}

Pile::Pile(Utils::CardType cardType) {
    (void)cardType;
}

std::unique_ptr<Card> Pile::PickCard() {
    if(cards.empty()){
        return nullptr;
    }
    auto card = std::move(cards.back());
    cards.pop_back();
    return card;
}

Card& Pile::ShowTopCard() {
    if(cards.empty()){
        throw std::out_of_range("Pile vide");
    }
    return *cards.back();
}

unsigned int Pile::getCount() const {
    return static_cast<unsigned int>(cards.size());
}

bool Pile::isEmpty() const {
    return cards.empty();
}

void Pile::addCard(const Card& card) {
    cards.push_back(std::unique_ptr<Card>(card.clone()));
}

void Pile::clear() {
    cards.clear();
}

const Core::Face& Core::RessourceCard::getFace(unsigned int i) const {
    if(i>1 || i<0){
        throw "ERROR";
    }
    return faces[i];
}

Face& Core::RessourceCard::getFaceMutable(unsigned int i) {
    return const_cast<Face&>(getFace(i));
}

// Sélectionne et mémorise la face visible utilisée sur le plateau.
void Core::RessourceCard::setVisibleFace(unsigned int i) {
    if(i >= 2){
        throw std::out_of_range("Indice de face invalide");
    }
    visibleFaceIndex = i;
}

Face& Core::RessourceCard::getVisibleFaceMutable() {
    if(visibleFaceIndex >= 2){
        throw std::out_of_range("Indice de face invalide");
    }
    return faces[visibleFaceIndex];
}

QJsonObject Card::toJson() const{
    QJsonObject json;
    json["name"] = name;
    return json;
}

Card Card::fromJson(const QJsonObject &json){
    Card card;

    if(json.contains("name") && json["name"].isString()){
        card.name = json["name"].toString();
    }
    
    return card;
}

QJsonObject RessourceCard::toJson() const{
    QJsonObject json = Card::toJson();
    json["domaine"] = static_cast<int>(domaine);
    json["recto"] = this->getFace(0).toJson();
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
        card.faces[0] = Face::fromJson(faceJson.toObject());
    }
    
    return card;
}

Loader::CardDatabase::CardDatabase(){
    const QString pathRessources = "ressources";
    const QDir directory(QDir(Json::JsonHandler::GetAssetsDirectory())
        .filePath(pathRessources));
    for (const QFileInfo& file : directory.entryInfoList({"*.json"}, QDir::Files)) {
        const QString name = file.completeBaseName();
        auto card = Json::JsonHandler::getInstance()->ReadCard(name, pathRessources);
        ressourceCards.push_back(static_cast<Core::RessourceCard*>(card));
    }
}

Loader::CardDatabase* Loader::CardDatabase::getInstance(){
    if(instance){
        return instance;
    }

    instance = new CardDatabase();
    return instance;
}
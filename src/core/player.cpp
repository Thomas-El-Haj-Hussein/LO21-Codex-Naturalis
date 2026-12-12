#include "player.h"
#include <memory>
#include <iostream>
using namespace Core;

/**
 * Retire et détruit l'unique carte de la main portant le nom demandé.
 * Un nom absent ou présent plusieurs fois ne désigne pas une carte de façon fiable;
 * dans ces cas, la main reste inchangée et la méthode retourne false.
 */
bool Player::removeCardFromHand(const string& name){
    auto toRemove = hand.end();
    for(auto it = hand.begin(); it != hand.end(); ++it){
        if(*it != nullptr && (*it)->getName().toStdString() == name){
            if(toRemove != hand.end()){
                return false;
            }
            toRemove = it;
        }
    }

    if(toRemove == hand.end()){
        return false;
    }

    delete *toRemove;
    hand.erase(toRemove);
    return true;
}

void Player::setSecretObjective(ObjectiveCard& oc){
    this->secretObjective = &oc;
}

bool Player::drawCardFromPile(Pile& p){
    if(p.isEmpty()){
        return false;
    }

    // La pile reste intacte si la copie ou l'allocation de la main échoue.
    std::unique_ptr<Card> cardCopy(p.ShowTopCard().clone());
    if(!cardCopy){
        return false;
    }

    hand.push_back(cardCopy.get());
    cardCopy.release();

    // Le retrait n'a lieu qu'une fois la copie effectivement présente dans la main.
    p.PickCard();
    return true;
}

Card* Player::getCardAtIndex(unsigned int index) const{
    if(index >= 1 && index <= hand.size()){
        return hand.at(index - 1);
    }

    return nullptr;
}

/**
 * Ajoute au plateau un clone de la carte de la main identifiée par le nom de c.
 * La carte n'est retirée de la main qu'après vérification de l'insertion effective.
 */
bool Player::playCardToBoard(RessourceCard& c, Vector2i pos){
    const string cardName = c.getName().toStdString();
    auto selected = hand.end();

    // Le nom est l'identifiant convenu; plusieurs correspondances rendent la sélection ambiguë.
    for(auto it = hand.begin(); it != hand.end(); ++it){
        if(*it != nullptr && (*it)->getName().toStdString() == cardName){
            if(selected != hand.end()){
                return false;
            }
            selected = it;
        }
    }

    if(selected == hand.end()){
        return false;
    }
    auto* selectedCard = dynamic_cast<RessourceCard*>(*selected);
    if(selectedCard == nullptr){
        return false;
    }

    auto& cards = board.getCards();
    const auto occupiedPosition = cards.find(pos);
    if(occupiedPosition != cards.end() && occupiedPosition->second != nullptr){
        return false;
    }

    // Le pointeur reste possédé ici jusqu'à ce que le plateau confirme son insertion.
    std::unique_ptr<RessourceCard> clonedCard(selectedCard->clone());
    board.addCard(pos, *clonedCard);

    const auto insertedCard = cards.find(pos);
    if(insertedCard == cards.end() || insertedCard->second != clonedCard.get()){
        return false;
    }

    clonedCard.release();
    delete *selected;
    hand.erase(selected);
    return true;
}

bool Player::operator==(const Player& other){
    if(this->getName() == other.getName()){
        return true;
    }
    else{
        return false;
    }
}

QJsonObject Player::toJson() const{
    QJsonObject json;
    json["name"] = QString::fromStdString(this->name);
    json["board"] = this->board.toJson();
    json["score"] = QJsonValue((int)this->score); // Hope score don't get it's last bit to 1 due to the representation of negative integer !
    json["human"] = human;
    json["phase"] = static_cast<int>(this->phase);

    QJsonObject qhand;

    unsigned int i = 0;

    for(auto it=hand.begin(); it != hand.end(); it++){
        QJsonObject _c = (*it)->toJson();
        
        if(dynamic_cast<Core::GoldenCard*>(*it)){
            _c["type"] = "golden";
        }
        else if(dynamic_cast<Core::RessourceCard*>(*it)){
            _c["type"] = "ressource";
        }
        else if(dynamic_cast<Core::ObjectiveCard*>(*it)){
            _c["type"] = "objective";
        }

        qhand.insert(QString::number(i), _c);
        i++;
    }

    json["hand"] = qhand;

    if(secretObjective != nullptr){
        json["secret"] = secretObjective->toJson();
    }

    return json;
}

Player Player::fromJson(const QJsonObject json){
    Player player(json.value("name").toString().toStdString());
    player.addScore(json.value("score").toInt());

    player.phase = static_cast<Utils::Phase>(json.value("phase").toInt());

    player.human = static_cast<bool>(json.value("human").toBool());

    QJsonObject qhand = json.value("hand").toObject();

    for(auto it = qhand.begin(); it != qhand.end(); it++){
        QJsonObject qcard = it.value().toObject();
        if(qcard.value("type") == "ressource"){
            RessourceCard _c = RessourceCard::fromJson(qcard);
            player.addCardToHand(_c);
        }
        else if(qcard.value("type") == "golden"){
            GoldenCard _c = GoldenCard::fromJson(qcard);
            player.addCardToHand(_c);
        }
        else if(qcard.value("type") == "objective"){
            ObjectiveCard _c = ObjectiveCard::fromJson(qcard);
            player.addCardToHand(_c);
        }
    }

    if(json.value("secret").isObject()){
        player.secretObjective = ObjectiveCard::fromJson(json.value("secret").toObject()).clone();
    }

    QJsonObject qboard = json.value("board").toObject();
    Board board = Board::fromJson(qboard);
    player.setBoard(board);

    return player;
}
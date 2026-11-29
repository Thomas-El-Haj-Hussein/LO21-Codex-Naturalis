#include "player.h"

using namespace Core;

Player::Player(const std::string& name)
    : name(name), score(0) {}

Player::~Player() {
    for(Card* card : hand){
        delete card;
    }
}

Player::Player(const Player& other)
    : name(other.name), board(other.board), score(other.score) {
    for(Card* card : other.hand){
        hand.push_back(card->clone());
    }
}

Player& Player::operator=(const Player& other) {
    if(this == &other){
        return *this;
    }

    for(Card* card : hand){
        delete card;
    }
    hand.clear();
    name = other.name;
    board = other.board;
    score = other.score;
    for(Card* card : other.hand){
        hand.push_back(card->clone());
    }
    return *this;
}

void Player::addCardToHand(const Card& card) {
    hand.push_back(card.clone());
}

// Retire uniquement une carte sélectionnée par son index dans la main.
void Player::removeCardFromHand(size_t index) {
    if(index >= hand.size()){
        return;
    }
    delete hand[index];
    hand.erase(hand.begin() + index);
}

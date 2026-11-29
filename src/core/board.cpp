#include "board.h"
#include "face.h"
#include <cstdlib>
#include <map>
#include <vector>

using namespace Core;

namespace {

    struct CornerOverlap {
        Utils::Vector2i cardPosition;
        RessourceCard* card;
        Utils::SlotPosition existingCorner;
        Utils::SlotPosition newCorner;
    };

    // Returns the single opposing-corner contact for each diagonal neighbour.
    std::vector<CornerOverlap> findCornerOverlaps(
        const std::map<Utils::Vector2i, RessourceCard*>& cards,
        Utils::Vector2i newPosition) {
        struct Direction {
            int x;
            int y;
            Utils::SlotPosition existingCorner;
            Utils::SlotPosition newCorner;
        };

        static const Direction directions[] = {
            {-1, -1, Utils::SlotPosition::TopRight, Utils::SlotPosition::BottomLeft},
            {-1,  1, Utils::SlotPosition::BottomRight, Utils::SlotPosition::TopLeft},
            { 1, -1, Utils::SlotPosition::TopLeft, Utils::SlotPosition::BottomRight},
            { 1,  1, Utils::SlotPosition::BottomLeft, Utils::SlotPosition::TopRight}
        };

        std::vector<CornerOverlap> overlaps;
        for(const Direction& direction : directions){
            const Utils::Vector2i neighbourPosition = {
                newPosition.x + direction.x,
                newPosition.y + direction.y
            };
            const auto neighbour = cards.find(neighbourPosition);
            if(neighbour == cards.end() || neighbour->second == nullptr){
                continue;
            }

            overlaps.push_back({
                neighbourPosition,
                neighbour->second,
                direction.existingCorner,
                direction.newCorner
            });
        }
        return overlaps;
    }

    bool areOpposingCorners(Utils::SlotPosition first,
                            Utils::SlotPosition second) {
        return (first == Utils::SlotPosition::TopLeft &&
                second == Utils::SlotPosition::BottomRight) ||
               (first == Utils::SlotPosition::TopRight &&
                second == Utils::SlotPosition::BottomLeft) ||
               (first == Utils::SlotPosition::BottomLeft &&
                second == Utils::SlotPosition::TopRight) ||
               (first == Utils::SlotPosition::BottomRight &&
                second == Utils::SlotPosition::TopLeft);
    }

    bool hasDuplicateCardOverlap(const std::vector<CornerOverlap>& overlaps) {
        std::map<const RessourceCard*, unsigned int> overlapCounts;
        for(const CornerOverlap& overlap : overlaps){
            if(++overlapCounts[overlap.card] > 1){
                return true;
            }
        }
        return false;
    }
}

Board::~Board() {
    for(auto& entry : cards){
        delete entry.second;
    }
}

Board::Board(const Board& other) {
    for(const auto& entry : other.cards){
        if(entry.second){
            cards[entry.first] = entry.second->clone();
        }
    }
}

Board& Board::operator=(const Board& other) {
    if(this == &other){
        return *this;
    }
    for(auto& entry : cards){
        delete entry.second;
    }
    cards.clear();
    for(const auto& entry : other.cards){
        if(entry.second){
            cards[entry.first] = entry.second->clone();
        }
    }
    return *this;
}

unsigned int Board::getRessourceCount(Utils::Ressource ressource) const {
    unsigned int count = 0;
    for(const auto& entry : cards){
        if(entry.second){
            count += entry.second->getVisibleFace().getRessourceCount(ressource);
        }
    }
    return count;
}

void Board::addCard(Utils::Vector2i position, RessourceCard& card) {
    if(cards.find(position) == cards.end()){
        cards[position] = card.clone();
    }
}

bool Board::doesCardExist(Utils::Vector2i position) const {
    auto card = cards.find(position);
    return card != cards.end() && card->second != nullptr;
}

RessourceCard* Board::getCard(Utils::Vector2i position) {
    auto card = cards.find(position);
    return card == cards.end() ? nullptr : card->second;
}

// ajouté pour le controller
bool Board::canPlace(const RessourceCard& card, Utils::Vector2i position,
                     unsigned int faceIndex) const {
    if(doesCardExist(position)){
        return false;
    }
    if(faceIndex >= 2){
        return false;
    }

    if(cards.empty()){
        return position.x == 0 && position.y == 0;
    }

    if(!card.getFace(faceIndex).isPlayable(const_cast<Board&>(*this))){
        return false;
    }

    const std::vector<CornerOverlap> overlaps =
        findCornerOverlaps(cards, position);
    if(hasDuplicateCardOverlap(overlaps)){
        return false;
    }

    for(const CornerOverlap& overlap : overlaps){
        if(!areOpposingCorners(overlap.existingCorner, overlap.newCorner)){
            return false;
        }
        if(overlap.card->getVisibleFace().isBorderVisible(overlap.existingCorner)){
            return true;
        }
    }

    return false;
}

// ajouté pour le controller
unsigned int Board::placeCard(RessourceCard& card, Utils::Vector2i position,
                              unsigned int faceIndex) {
    if(!canPlace(card, position, faceIndex)){
        return 0;
    }

    auto placed = std::unique_ptr<RessourceCard>(card.clone());
    RessourceCard* placedCard = placed.get();
    placedCard->setVisibleFace(faceIndex);
    cards[position] = placedCard;
    placed.release();

    const std::vector<CornerOverlap> overlaps =
        findCornerOverlaps(cards, position);
    for(const CornerOverlap& overlap : overlaps){
        if(overlap.card->getVisibleFace().isBorderVisible(overlap.existingCorner)){
            overlap.card->getVisibleFaceMutable().markBorderCovered(
                overlap.existingCorner);
        }
    }

    return placedCard->getFace(faceIndex).getImmediateScore();
}

// ajouté pour le controller
Shop::Shop(Pile& resourcePile, Pile& goldenPile)
    : resourcePile(resourcePile), goldenPile(goldenPile) {}

// ajouté pour le controller
void Shop::setup() {
    resourceCards.clear();
    goldenCards.clear();
    for(unsigned int i = 0; i < 2 && !resourcePile.isEmpty(); ++i){
        auto card = resourcePile.PickCard();
        if(card){
            resourceCards.push_back(std::unique_ptr<RessourceCard>(
                static_cast<RessourceCard*>(card.release())));
        }
    }
    for(unsigned int i = 0; i < 2 && !goldenPile.isEmpty(); ++i){
        auto card = goldenPile.PickCard();
        if(card){
            goldenCards.push_back(std::unique_ptr<GoldenCard>(
                static_cast<GoldenCard*>(card.release())));
        }
    }
}

// ajouté pour le controller
const RessourceCard* Shop::getVisibleResource(unsigned int index) const {
    return index < resourceCards.size() ? resourceCards[index].get() : nullptr;
}

// ajouté pour le controller
const GoldenCard* Shop::getVisibleGolden(unsigned int index) const {
    return index < goldenCards.size() ? goldenCards[index].get() : nullptr;
}

// ajouté pour le controller
std::unique_ptr<RessourceCard> Shop::takeVisibleResource(unsigned int index) {
    if(index >= resourceCards.size()){
        return nullptr;
    }
    auto taken = std::move(resourceCards[index]);
    resourceCards.erase(resourceCards.begin() + index);
    if(!resourcePile.isEmpty()){
        auto replacement = resourcePile.PickCard();
        if(replacement){
            resourceCards.insert(resourceCards.begin() + index,
                std::unique_ptr<RessourceCard>(
                    static_cast<RessourceCard*>(replacement.release())));
        }
    }
    return taken;
}

// ajouté pour le controller
std::unique_ptr<GoldenCard> Shop::takeVisibleGolden(unsigned int index) {
    if(index >= goldenCards.size()){
        return nullptr;
    }
    auto taken = std::move(goldenCards[index]);
    goldenCards.erase(goldenCards.begin() + index);
    if(!goldenPile.isEmpty()){
        auto replacement = goldenPile.PickCard();
        if(replacement){
            goldenCards.insert(goldenCards.begin() + index,
                std::unique_ptr<GoldenCard>(
                    static_cast<GoldenCard*>(replacement.release())));
        }
    }
    return taken;
}

// ajouté pour le controller
bool Shop::hasVisibleResource(unsigned int index) const {
    return index < resourceCards.size() && resourceCards[index] != nullptr;
}

// ajouté pour le controller
bool Shop::hasVisibleGolden(unsigned int index) const {
    return index < goldenCards.size() && goldenCards[index] != nullptr;
}
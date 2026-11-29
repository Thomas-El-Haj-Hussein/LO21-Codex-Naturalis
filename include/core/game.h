#pragma once
// Etat global de la partie, joueur actif, phases et piles.
#include "card.h"
#include "board.h"
#include "player.h"
#include <string>
#include <vector>

namespace Core {

    enum class GamePhase {
        WaitingForCard,
        WaitingForDraw
    };

    enum class DrawSource {
        ResourceVisible0,
        ResourceVisible1,
        GoldenVisible0,
        GoldenVisible1,
        ResourcePile,
        GoldenPile
    };

    // Source unique de vérité : joueurs, joueur actif, phases et pioches.
    class Game {
        private:
            Pile resourcePile;
            Pile goldenPile;
            Shop shop;
            std::vector<Player> players;
            Player* playing;
            GamePhase phase;
        public:
            Game();
            // ajouté pour le controller
            void startGame(const std::vector<std::string>& playerNames);
            // ajouté pour le controller
            Player& getCurrentPlayer();
            // ajouté pour le controller
            const Player& getCurrentPlayer() const;
            // ajouté pour le controller
            Player& getPlayer(const std::string& name);
            // ajouté pour le controller
            const std::vector<Player>& getPlayers() const {return players;}
            // ajouté pour le controller
            GamePhase getPhase() const {return phase;}
            // ajouté pour le controller
            const Shop& getShop() const {return shop;}
            // ajouté pour le controller
            bool playCard(size_t handIndex, Utils::Vector2i position, unsigned int faceIndex);
            // ajouté pour le controller
            bool drawCard(DrawSource source);
            // ajouté pour le controller
            void nextTurn();
    };
}
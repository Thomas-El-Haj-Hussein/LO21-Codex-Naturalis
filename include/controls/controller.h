#pragma once
#include "utils.h"
#include "player.h"
#include "game.h"
#include "viewer.h"
#include <iostream>
#include <memory>
#include <vector>
#include <cstddef>
namespace Control {

    using namespace Core;
    using Utils::Vector2i;

    // Strategy Pattern, thanks to M. Jouglet

    class StrategyPlacement{
        public:
            virtual ~StrategyPlacement() = default;
            virtual bool canPlace(const Card& card, Player& player, const Vector2i& position) const = 0;
    };

    class ConcretePlacementAI : public StrategyPlacement{
        public:
            bool canPlace(const Card& card, Player& player, const Vector2i& position) const override;
    };

    class ConcretePlacementStarter : public StrategyPlacement{
        public:
            bool canPlace(const Card& card, Player& player, const Vector2i& position) const override;
    };

    class ConcretePlacementNeighbor : public StrategyPlacement{
        private:
            bool hasNeightboor(Board& board, const Vector2i position) const;
            bool isNeighboorBorderFree(Board& board, const Vector2i& position, const Vector2i& move, Utils::SlotPosition sp) const;
        public:
            bool canPlace(const Card& card, Player& player, const Vector2i& position) const override;
    };

    class Controller{
        protected:
            Game& game;
            View::Viewer& viewer;
        public:
            /**
             * Lie le Controller à une partie existante.
             * @param game Partie dont le Controller orchestre les actions.
             * @return Aucun; construit le Controller en phase de placement.
             * @details Initialise la pose comme non réussie; la partie doit rester en vie pendant
             *          toute la durée du Controller.
             */
            Controller(Game& game, View::Viewer& viewer);
            virtual ~Controller() = default;
            
            /**
             * Distribue une Starter, deux cartes Ressource et une carte Dorée à chaque joueur,
             * puis mémorise le nom de sa Starter.
             * @return Aucun.
             * @details À appeler après l'ajout de tous les joueurs. Le setup échoue si une pile
             *          ne permet pas de distribuer les cartes requises.
             * @details L'initialisation ne peut être appelée qu'une fois; l'ordre et le nombre
             *          des joueurs doivent rester inchangés après cet appel.
             * @throws std::logic_error si une initialisation a déjà commencé, si une pile est
             *          insuffisante ou si une distribution échoue.
             */
            void setupGame();

            // Template Pattern, will be used to define new logique for AI Player
            virtual void initalSetupHook();
            virtual void playHook(Request r);
            virtual void drawHook(Request r);

            /**
             * @brief Reçoit un message d'input à traiter dans le Controller
             * Se référer à Input parseCommand et la struct Request
             * /!\ Doit être implémenter
             * @param r 
             */
            void inform(Request r);

            bool canPlaceCard(const Card& card, Player& player, const Vector2i& position, const StrategyPlacement& strategy);
            bool canPlaceCard(const Card& card, Player& player);

            bool placeCard(RessourceCard& card, Player& player, const Vector2i& position);
            bool placeCard(const ObjectiveCard& card, Player& player);
    };

    class ControllerWithAI : public Controller {
        private:
            Utils::Vector2i findNextFreePos(const Core::Board& board, Utils::Domaine domaine) const;
        public:
            explicit ControllerWithAI(Game& game, View::Viewer& viewer) : Controller(game, viewer) {};
            void initalSetupHook() override;
            void playHook(Request r) override;
            void drawHook(Request r) override;

            void playAITurn(); //envoie des requêtes à l'IA
    };
}

#pragma once
#include "card.h"
#include "board.h"
#include "player.h"
#include "input.h"
#include "viewer.h"

namespace View {

    class ConsolerInitializer {
        private:
            int displayMainMenu();
        public:
            ConsolerInitializer() = default;

            /**
             * Initialise une partie console puis traite les commandes jusqu'à la fin de l'entrée
             * ou jusqu'à ce que le joueur demande à quitter.
             */
            void run();
    };

    class ConsoleViewer : public Viewer {
    public:
        static ConsoleViewer& getInstance() {
            static ConsoleViewer instance;
            return instance;
        }
        ConsoleViewer(const ConsoleViewer&) = delete;
        ConsoleViewer& operator=(const ConsoleViewer&) = delete;

        void printCard(const Core::Card& card);               // Carte
        void printCard(const Core::RessourceCard& card);      // Carte ressource
        void printHand(const Core::Player& player) override;           // Main d'un joueur
        void printInitialHandWithObjectives(
            const Core::Player& player,
            const Core::ObjectiveCard& objective1,
            const Core::ObjectiveCard& objective2
        );
        void printBoard(const Core::Player& player, const Utils::Vector2i* center = nullptr) override;  // Plateau  joueur vue autour de center 
        void showScore(const Core::Player& player)override;           // Score d'un joueur
        void printCards(const std::vector<const Core::Card*>& cards);  // Cartes aff en ligne
        void clearScreen() override;
        Control::Request readRequest();                // affiche "> " puis lit une ligne
        void printHelp() override;                              // liste des commandes
        void printMessage(const std::string& msg) override;     // message ou erreur
        void printPile(const Core::Pile& pile, const std::string& name);//afficher les piles
        void printPiles(Core::Pile& ressourcePile,
                Core::Pile& goldenPile,
                Core::Pile& objectivePile);
        void printMarket(
            const Core::RessourceCard* resource1,
            const Core::RessourceCard* resource2,
            const Core::GoldenCard* golden1,
            const Core::GoldenCard* golden2
        ) override;
        void printCommonObjectives(
            const Core::ObjectiveCard* objective1,
            const Core::ObjectiveCard* objective2,
            const std::string& heading = "OBJECTIFS COMMUNS",
            const std::string& label1 = "Objectif 1",
            const std::string& label2 = "Objectif 2"
        ) override;
        void printSecretObjective(const Core::ObjectiveCard& objective) override;

    private:
        ConsoleViewer() = default;
    };
}
#pragma once
#include "card.h"
#include "board.h"
#include "player.h"
#include "input.h"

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

    class ConsoleViewer {
    public:
        static ConsoleViewer& getInstance() {
            static ConsoleViewer instance;
            return instance;
        }
        ConsoleViewer(const ConsoleViewer&) = delete;
        ConsoleViewer& operator=(const ConsoleViewer&) = delete;

        void printCard(const Core::Card& card);               // Carte
        void printCard(const Core::RessourceCard& card);      // Carte ressource
        void printHand(const Core::Player& player);           // Main d'un joueur
        void printBoard(const Core::Player& player, const Utils::Vector2i* center = nullptr);  // Plateau  joueur vue autour de center 
        void showScore(const Core::Player& player);           // Score d'un joueur
        void printCards(const std::vector<const Core::RessourceCard*>& cards);  // Cartes aff en ligne
        void clearScreen();
        Control::Request readRequest();                // affiche "> " puis lit une ligne
        void printHelp();                              // liste des commandes
        void printMessage(const std::string& msg);     // message ou erreur

    private:
        ConsoleViewer() = default;
    };
}
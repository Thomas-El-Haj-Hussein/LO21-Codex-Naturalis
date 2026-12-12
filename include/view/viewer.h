#pragma once
#include "card.h"
#include "player.h"
#include "utils.h"
#include <string>

namespace View {

    class Viewer {
        public:
            virtual ~Viewer() = default;

            virtual void printMessage(const std::string& msg) = 0;
            virtual void clearScreen() = 0;
            virtual void printHelp() = 0;
            virtual void printHand(const Core::Player& player) = 0;
            virtual void printBoard(const Core::Player& player, const Utils::Vector2i* center = nullptr) = 0;
            virtual void showScore(const Core::Player& player) = 0;
            virtual void printMarket(
                const Core::RessourceCard* resource1,
                const Core::RessourceCard* resource2,
                const Core::GoldenCard* golden1,
                const Core::GoldenCard* golden2
            ) = 0;
            virtual void printCommonObjectives(
                const Core::ObjectiveCard* objective1,
                const Core::ObjectiveCard* objective2,
                const std::string& heading = "OBJECTIFS COMMUNS",
                const std::string& label1 = "Objectif 1",
                const std::string& label2 = "Objectif 2"
            ) = 0;
            virtual void printSecretObjective(const Core::ObjectiveCard& objective) = 0;
    }; //les 9 methodes du controller
}
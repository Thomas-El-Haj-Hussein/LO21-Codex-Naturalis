#pragma once
#include <string>
#include <sstream>
#include <vector>
#include "utils.h"
#include "controller.h"

namespace Control {

    using namespace Utils;

    // Transforme la ligne en Request
    inline Request parseCommand(const std::string& line) {
        std::istringstream in(line);
        std::vector<std::string> w;
        for (std::string s; in >> s; ) w.push_back(s);

        Request r;
        auto invalid = [&](const std::string& msg) {
            r.type = ActionType::Invalid;
            r.error = msg;
            return r;
        };

        if (w.empty()) return invalid("Commande vide. Tape 'aide'.");
        const std::string& cmd = w[0];

        if (cmd == "poser") {
            if (w.size() != 4) return invalid("Usage : poser <n° carte> <x> <y>");
            try {
                r.cardIndex = std::stoi(w[1]); //stoi convertit x et y en nombres
                r.position = { std::stoi(w[2]), std::stoi(w[3]) };
            } catch (...) {
                return invalid("Le numero de carte et la position doivent etre des nombres.");
            }
            r.type = ActionType::PlayCard;
        }
        else if (cmd == "piocher") {
            if (w.size() != 2)
                return invalid("Usage : piocher <ressource|dorure>");

            if (w[1] == "ressource")
                r.drawFrom = Utils::CardType::Ressource;
            else if (w[1] == "dorure")
                r.drawFrom = Utils::CardType::Golden;
            else
                return invalid("La pile doit etre 'ressource' ou 'dorure'.");

            r.drawSlot = 0;
            r.type = ActionType::DrawCard;
        }
        else if (cmd == "shop") {
            if (w.size() == 1) {
                // Consulter le marché.
                r.type = ActionType::ShowShop;
            }
            else if (w.size() == 3) {
                // Prendre une carte visible du marché.
                if (w[1] == "ressource")
                    r.drawFrom = Utils::CardType::Ressource;
                else if (w[1] == "dorure")
                    r.drawFrom = Utils::CardType::Golden;
                else
                    return invalid("Choisissez 'ressource' ou 'dorure'.");

                if (w[2] != "1" && w[2] != "2")
                    return invalid("La carte du marche doit etre 1 ou 2.");

                r.drawSlot = std::stoi(w[2]);
                r.type = ActionType::DrawCard;
            }
            else {
                return invalid("Usage : shop | shop <ressource|dorure> <1|2>");
            }
        }
        else if (cmd == "main") {
            if (w.size() > 2)
                return invalid("Usage : main [nom_joueur]");

            if (w.size() == 2)
                r.targetPlayer = w[1];

            r.type = ActionType::ShowHand;
        }
        else if (cmd == "plateau") {
            if (w.size() == 2) {
                r.targetPlayer = w[1];
            }
            else if (w.size() == 3) {
                try {
                    r.position = { std::stoi(w[1]), std::stoi(w[2]) };
                    r.hasPosition = true;
                } catch (...) {
                    return invalid("Usage : plateau [nom_joueur] [x y]");
                }
            }
            else if (w.size() == 4) {
                r.targetPlayer = w[1];
                try {
                    r.position = { std::stoi(w[2]), std::stoi(w[3]) };
                    r.hasPosition = true;
                } catch (...) {
                    return invalid("Usage : plateau [nom_joueur] [x y]");
                }
            }
            else if (w.size() != 1) {
                return invalid("Usage : plateau [nom_joueur] [x y]");
            }

            r.type = ActionType::ShowBoard;
        }
        else if (cmd == "objectif") {

            if (w.size() == 1) {
                // Consulter son objectif secret.
                r.type = ActionType::ShowSecretObjective;
            }
            else if (w.size() == 2) {
                // Sélectionner un objectif pendant l'initialisation.
                if (w[1] != "1" && w[1] != "2")
                    return invalid("Le choix doit etre 1 ou 2.");

                r.cardIndex = std::stoi(w[1]);
                r.type = ActionType::ChooseObjective;
            }
            else {
                return invalid("Usage : objectif [1|2]");
            }
        }else if (cmd == "objectifs") {
            if (w.size() != 1)
                return invalid("Usage : objectifs");

            r.type = ActionType::ShowCommonObjectives;
        }
        else if (cmd == "flip") {
            if (w.size() != 2)
                return invalid("Usage : flip <n° carte>");

            try {
                r.cardIndex = std::stoi(w[1]);
            } catch (...) {
                return invalid("L'index doit être un entier");
            }
            r.type = ActionType::FlipCard;
        }
        else if (w.size() == 2 && cmd == "retourner"){
            try {
                r.cardIndex = std::stoi(w[1]);
            } catch (...) {
                return invalid("L'index doit être un entier");
            }
            r.type = ActionType::FlipCard;
        }
        else if (w.size() == 1 && cmd == "plateau")  r.type = ActionType::ShowBoard;
        else if (w.size() == 1 && cmd == "score")    r.type = ActionType::ShowScore;
        else if (w.size() == 1 && cmd == "aide")     r.type = ActionType::Help;
        else if (w.size() == 1 && cmd == "quitter")  r.type = ActionType::Quit;
        else if (w.size() == 2 && cmd == "sauvegarder"){
            r.saveLocation = w[1];
            r.type = ActionType::Save;
        }
        else return invalid("Commande inconnue : " + cmd + ". Tape 'aide'.");

        return r;
    }

    class ConsoleInput{
        private:
            Controller& controller;
            bool inGame;
        public:
            ConsoleInput(Controller& ctrl);
    };
}
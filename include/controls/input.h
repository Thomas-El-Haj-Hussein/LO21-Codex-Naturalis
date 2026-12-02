#pragma once
#include <string>
#include <sstream>
#include <vector>
#include "utils.h"

namespace Control {

    enum class ActionType {
        PlayCard,    // poser <n° carte> <recto|verso> <x> <y>
        DrawCard,    // piocher <ressource|doree> [1|2]
        ShowHand,    // main
        ShowBoard,   // plateau
        ShowScore,   // score
        Help,        // aide
        Quit,        // quitter
        Invalid      // commande invalid
    };

    struct Request {
        ActionType type = ActionType::Invalid;
        int cardIndex = 0;                                       // PlayCard : n° dans la main (à partir de 1)
        bool rectoVisible = true;                                // PlayCard : face choisie
        Utils::Vector2i position{0, 0};                          // PlayCard : position voulue
        Utils::CardType drawFrom = Utils::CardType::Ressource;   // DrawCard : pile
        int drawSlot = 0;                                        // DrawCard : 0 = pioche, 1 ou 2 = carte visible
        std::string error;                                       // Invalid : message pour le joueur
    };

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
            if (w.size() != 5) return invalid("Usage : poser <n° carte> <recto|verso> <x> <y>");
            try {
                r.cardIndex = std::stoi(w[1]);
                r.position = { std::stoi(w[3]), std::stoi(w[4]) };
            } catch (...) {
                return invalid("Le numero de carte et la position doivent etre des nombres.");
            }
            if (w[2] == "recto")      r.rectoVisible = true;
            else if (w[2] == "verso") r.rectoVisible = false;
            else return invalid("La face doit etre 'recto' ou 'verso'.");
            r.type = ActionType::PlayCard;
        }
        else if (cmd == "piocher") {
            if (w.size() < 2 || w.size() > 3) return invalid("Usage : piocher <ressource|doree> [1|2]");
            if (w[1] == "ressource")  r.drawFrom = Utils::CardType::Ressource;
            else if (w[1] == "doree") r.drawFrom = Utils::CardType::Golden;
            else return invalid("La pile doit etre 'ressource' ou 'doree'.");
            if (w.size() == 3) {
                if (w[2] != "1" && w[2] != "2") return invalid("La carte visible doit etre 1 ou 2.");
                r.drawSlot = std::stoi(w[2]);
            }
            r.type = ActionType::DrawCard;
        }
        else if (w.size() == 1 && cmd == "main")     r.type = ActionType::ShowHand;
        else if (w.size() == 1 && cmd == "plateau")  r.type = ActionType::ShowBoard;
        else if (w.size() == 1 && cmd == "score")    r.type = ActionType::ShowScore;
        else if (w.size() == 1 && cmd == "aide")     r.type = ActionType::Help;
        else if (w.size() == 1 && cmd == "quitter")  r.type = ActionType::Quit;
        else return invalid("Commande inconnue : " + cmd + ". Tape 'aide'.");

        return r;
    }
}
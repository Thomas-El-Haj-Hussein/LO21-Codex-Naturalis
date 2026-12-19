#pragma once
#include <string>
#include <QString>
#include <array>
#include <QColor>

namespace Utils {
    /*! \struct Vector2i
    \brief A simple structure to handle 2D - Vector of Integer
    \note Useful to handle position logic
    */
    struct Vector2i {
        int x;
        int y;

        bool operator<(const Vector2i& other) const {
            return x < other.x || (x == other.x && y < other.y);
        }

        std::string toString() const {
            return std::to_string(x) + "," + std::to_string(y);
        }

        static Vector2i fromString(std::string index) {
            int i = index.find(',');
            return {std::stoi(index.substr(0,i)), std::stoi(index.substr(i+1))};
        }
    };

    enum class ActionType {
        PlayCard,    // poser <n° carte> <x> <y>
        FlipCard,    // retourner <n° carte>
        DrawCard,    // piocher <ressource|dorure> [1|2]
        ShowHand,    // main
        ShowShop,    // marché
        ShowBoard,   // plateau
        ShowScore,   // score
        Help,        // aide
        Quit,        // quitter
        Save,
        Invalid      // commande invalid
    };

    enum class Domaine {
        Champignon,
        Animal,
        Insecte,
        Vegetal,
        None
    };

    enum class Ressource {
        Empty,
        Champignon,
        Animal,
        Insecte,
        Vegetal,
        Ink,
        Feather,
        Tome
    };

    const std::array<QString, 8> ressourceNames = {
        "Vide",
        "Champignon",
        "Animal",
        "Insecte",
        "Végétal",
        "Encrier",
        "Plume",
        "Manuscript"
    };

    const std::array<QString, 7> ressourceIconNames = {
        "champignon.png",
        "animal.png",
        "insecte.png",
        "vegetal.png",
        "encrier.png",
        "plume.png",
        "manuscript.png"
    };

    enum class SlotPosition {
        Center,
        TopLeft,
        TopRight,
        BottomLeft,
        BottomRight
    };

    enum class CardType {
        Base,
        Ressource,
        Golden,
        Goal
    };


    enum class Phase{
        ChoseObjectif,
        ChoseStarter,
        Playing,
        Drawing
    };

    const std::array<QColor, 5> domainColorCodes = {
        QColor(230, 0, 0),     
        QColor(0, 90, 255),    
        QColor(155, 0, 220),   
        QColor(0, 200, 55),    
        QColor(255, 245, 150)
    };

    struct Request {
        ActionType type = ActionType::Invalid;
        int cardIndex = 0;                                       // PlayCard : n° dans la main (à partir de 1)
        bool rectoVisible = true;                                // PlayCard : face choisie
        Vector2i position{0, 0};                          // PlayCard : position voulue
        bool hasPosition = false;                         // ShowBoard : true si un centre de vue est donne dans position
        CardType drawFrom = Utils::CardType::Ressource;   // DrawCard : pile
        int drawSlot = 0;                                        // DrawCard : 0 = pioche, 1 ou 2 = carte visible
        std::string saveLocation;
        std::string error;                                       // Invalid : message pour le joueur
        std::string targetPlayer; // ShowHand / ShowBoard : joueur à consulter
    };
}
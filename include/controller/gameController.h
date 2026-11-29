#pragma once
// Couche C++ independante de Qt reliant les vues au modele.

#include "game.h"
#include "utils.h"
#include <array>
#include <map>
#include <string>
#include <vector>

namespace Controller {

    // Résultat uniforme d'une demande de la View au Controller.
    struct ActionResult {
        bool success;          // Indique si le Model a accepté l'action.
        std::string message;   // Explique le résultat à afficher dans la View.
    };

    // Vue non propriétaire; les pointeurs restent valides jusqu'à modification du marché.
    struct MarketView {
        std::array<const Core::RessourceCard*, 2> resources{{nullptr, nullptr}}; // Deux Ressources visibles.
        std::array<const Core::GoldenCard*, 2> goldens{{nullptr, nullptr}};     // Deux Dorées visibles.
    };

    // Orchestre les demandes des Views et délègue toute règle métier au Model.
    class GameController {
    public:
        // Ces vues ne possèdent pas les cartes; leurs pointeurs sont invalidés si le Model les retire.
        using BoardView = std::map<Utils::Vector2i, const Core::RessourceCard*>;
        using HandView = std::vector<const Core::Card*>;

        // Prépare la configuration des joueurs; le démarrage reste explicite via startGame().
        GameController(Core::Game& game, const std::vector<std::string>& playerNames);

        // Démarre la partie dans Game et refuse toute seconde initialisation.
        ActionResult startGame();

        // Retourne les noms des joueurs sans exposer leurs objets internes au Model.
        std::vector<std::string> getPlayers() const;

        // Donne accès en lecture seule au joueur que Game désigne comme actif.
        const Core::Player& getCurrentPlayer() const;

        // Fournit à la View les cartes de la main courante sous forme de pointeurs constants.
        HandView getCurrentHand() const;

        // Fournit à la View les cartes placées sur le plateau courant.
        BoardView getCurrentBoard() const;

        // Retourne le score courant détenu par Player.
        unsigned int getCurrentScore() const;

        // Retourne les quatre cartes visibles appartenant au Shop.
        MarketView getMarket() const;

        // Fournit la main d'un joueur identifié par son nom, en lecture seule.
        HandView getHand(const std::string& playerName) const;

        // Retourne le score d'un joueur identifié par son nom.
        unsigned int getScore(const std::string& playerName) const;

        // Fournit le plateau d'un joueur identifié par son nom, en lecture seule.
        BoardView getBoard(const std::string& playerName) const;

        // Retourne la position du joueur courant dans la liste du Model.
        std::size_t getCurrentPlayerIndex() const;

        // Retourne la phase directement depuis Game, sans état miroir.
        Core::GamePhase getPhase() const;

        // Contrôle la phase et l'index, puis délègue la validation de pose à Game et Board.
        ActionResult playCard(std::size_t handIndex, Utils::Vector2i position,
                              unsigned int faceIndex = 0);

        // Contrôle la phase puis délègue la pioche à Game, qui termine le tour en cas de succès.
        ActionResult drawCard(Core::DrawSource source);

    private:
        // Retrouve un joueur dans Game afin de ne pas conserver une seconde liste d'objets.
        const Core::Player& getPlayer(const std::string& playerName) const;

        Core::Game& game;                       // Modèle de référence, propriétaire de l'état de partie.
        std::vector<std::string> playerNames;   // Configuration consommée lors du démarrage explicite.
        bool started;                           // Empêche une double initialisation par ce Controller.
    };
}

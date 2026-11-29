#include "gameController.h"
#include <stdexcept>

namespace Controller {

    // Conserve les noms à démarrer, ou détecte une partie déjà créée dans le Model.
    GameController::GameController(Core::Game& game,
                                   const std::vector<std::string>& playerNames)
        : game(game), playerNames(playerNames),
          started(!game.getPlayers().empty()) {
        if(started){
            this->playerNames.clear();
        }
    }

    // Démarre la partie une seule fois en déléguant la validation au Model.
    ActionResult GameController::startGame() {
        if(started){
            return {false, "La partie a deja ete demarree."};
        }

        try {
            game.startGame(playerNames);
        }
        catch(const std::invalid_argument& error){
            return {false, error.what()};
        }

        started = true;
        playerNames.clear();
        return {true, "Partie demarree."};
    }

    // Retourne les noms des joueurs sans exposer leurs objets modifiables.
    std::vector<std::string> GameController::getPlayers() const {
        std::vector<std::string> playerNames;
        for(const Core::Player& player : game.getPlayers()){
            playerNames.push_back(player.getName());
        }
        return playerNames;
    }

    // Retourne le joueur actif et signale clairement une consultation prématurée.
    const Core::Player& GameController::getCurrentPlayer() const {
        if(!started){
            throw std::logic_error("La partie n'a pas encore ete demarree.");
        }
        return game.getCurrentPlayer();
    }

    // Présente la main du joueur courant sans exposer de pointeurs modifiables.
    GameController::HandView GameController::getCurrentHand() const {
        return getHand(getCurrentPlayer().getName());
    }

    // Présente le plateau du joueur courant en lecture seule.
    GameController::BoardView GameController::getCurrentBoard() const {
        return getBoard(getCurrentPlayer().getName());
    }

    // Retourne le score courant détenu par le Model.
    unsigned int GameController::getCurrentScore() const {
        return getCurrentPlayer().getScore();
    }

    // Construit une vue en lecture seule des deux marchés du Shop.
    MarketView GameController::getMarket() const {
        MarketView market;
        const Core::Shop& shop = game.getShop();
        for(unsigned int index = 0; index < 2; ++index){
            market.resources[index] = shop.getVisibleResource(index);
            market.goldens[index] = shop.getVisibleGolden(index);
        }
        return market;
    }

    // Recherche un joueur dans la liste de référence du Model.
    const Core::Player& GameController::getPlayer(
        const std::string& playerName) const {
        if(!started){
            throw std::logic_error("La partie n'a pas encore ete demarree.");
        }
        for(const Core::Player& player : game.getPlayers()){
            if(player.getName() == playerName){
                return player;
            }
        }
        throw std::out_of_range("Joueur inconnu du controller.");
    }

    // Retourne la main d'un joueur sous forme de références constantes.
    GameController::HandView GameController::getHand(
        const std::string& playerName) const {
        HandView hand;
        for(const Core::Card* card : getPlayer(playerName).getHand()){
            hand.push_back(card);
        }
        return hand;
    }

    // Retourne le score d'un joueur sans dupliquer sa valeur.
    unsigned int GameController::getScore(const std::string& playerName) const {
        return getPlayer(playerName).getScore();
    }

    // Copie les références constantes des cartes du plateau pour la View.
    GameController::BoardView GameController::getBoard(
        const std::string& playerName) const {
        BoardView boardView;
        const auto& cards = getPlayer(playerName).getBoard().getCards();
        for(const auto& entry : cards){
            if(entry.second != nullptr){
                boardView.emplace(entry.first, entry.second);
            }
        }
        return boardView;
    }

    // Calcule l'index du joueur actif à partir de la liste du Model.
    std::size_t GameController::getCurrentPlayerIndex() const {
        const Core::Player& currentPlayer = getCurrentPlayer();
        const std::vector<Core::Player>& players = game.getPlayers();
        for(std::size_t index = 0; index < players.size(); ++index){
            if(&players[index] == &currentPlayer){
                return index;
            }
        }
        throw std::logic_error("Le joueur courant n'appartient pas a la partie.");
    }

    // Expose la phase actuelle sans maintenir une copie dans le Controller.
    Core::GamePhase GameController::getPhase() const {
        return game.getPhase();
    }

    // Valide les paramètres simples puis délègue toute règle de pose au Model.
    ActionResult GameController::playCard(std::size_t handIndex,
                                          Utils::Vector2i position,
                                          unsigned int faceIndex) {
        if(!started){
            return {false, "La partie n'a pas encore ete demarree."};
        }
        if(game.getPhase() != Core::GamePhase::WaitingForCard){
            return {false, "La phase actuelle n'autorise pas de poser une carte."};
        }
        if(handIndex >= game.getCurrentPlayer().getHand().size()){
            return {false, "Index de carte hors limites."};
        }
        if(!game.playCard(handIndex, position, faceIndex)){
            return {false, "Le Model a refuse le placement de la carte."};
        }
        return {true, "Carte posee; le joueur doit maintenant piocher."};
    }

    // Délègue la pioche au Model, qui avance le tour uniquement en cas de succès.
    ActionResult GameController::drawCard(Core::DrawSource source) {
        if(!started){
            return {false, "La partie n'a pas encore ete demarree."};
        }
        if(game.getPhase() != Core::GamePhase::WaitingForDraw){
            return {false, "La phase actuelle n'autorise pas de piocher."};
        }
        if(!game.drawCard(source)){
            return {false, "Aucune carte n'est disponible pour cette pioche."};
        }
        return {true, "Carte piochee; le tour est passe au joueur suivant."};
    }

}

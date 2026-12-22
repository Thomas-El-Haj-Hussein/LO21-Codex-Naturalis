#include "consoleViewer.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <set>
#include <map>
#include <algorithm>
#include <iomanip>
#include <limits>
#include "controller.h"
#include "json.h"
#include <QDir>
#include <QApplication>
#include <QString>

using namespace View;

int ConsolerInitializer::displayMainMenu(){
    while(true){
        std::cout << "1. Commencer une partie (en cours d'implementation)" << std::endl;
        std::cout << "2. Commencer une partie contre l'ordinateur (en cours d'implementation)" << std::endl;
        std::cout << "3. Charger une partie (en cours d'implementation, remonter les bugs svp)" << std::endl;
        std::cout << "4. Quitter" << std::endl;
        int choice = 0;
        if(!(std::cin >> choice)){
            if(std::cin.eof()){
                return 0;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Saisie invalide. Choisissez une option entre 1 et 4.\n";
            continue;
        }

        if(choice >= 1 && choice <= 4){
            return choice;
        }

        std::cout << "Choix invalide. Choisissez une option entre 1 et 4.\n";
    }
}

void ConsolerInitializer::run(){
    int choice = displayMainMenu();
    if(choice == 0 || choice == 4){
        return;
    }

    // Testing purpose
    string save_choice = "";
    bool status = true;
    if(choice == 3){
        while(status){
            QDir dir(QApplication::applicationDirPath().append("/").append("saves"));
            QStringList saves = dir.entryList(QStringList() << "*.json");
            for(auto it = saves.begin(); it != saves.end(); it++){
                QFileInfo file = QFileInfo(dir.absolutePath().append("/").append(*it));
                std::cout << "Sauvegarde : " << file.baseName().toStdString() << std::endl;
            }
            std::cout << "Vos choix (quitter pour sortir) (nom de la sauvegarde pour reprendre) : " << std::endl;
            std::cin >> save_choice;
            for(auto it = saves.begin(); it != saves.end(); it++){
                if(save_choice == QFileInfo(dir.absolutePath().append("/").append(*it)).baseName().toStdString()){
                    status = false;
                    break;
                }
            }
            if(save_choice == "quitter" || save_choice == "q"){
                this->run();
            }
        }
        Core::Game* game = Json::JsonHandler::getInstance()->ReadGame(QString::fromStdString(save_choice));
        Control::Controller controller(*game, ConsoleViewer::getInstance());
        Control::ConsoleInput ci(controller);
    }

    if(choice == 2){
        Core::Game game;
        int numberPlayer = 2;
        while(true){
            std::string name;
            std::cout << "Nom du joueur > ";
            if(!(std::cin >> name)){
                return;
            }
            game.addPlayer(Core::Player(name));
            game.addPlayer(Core::Player("Tybor", false));

            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            Control::ControllerWithAI controller(game, ConsoleViewer::getInstance());
            controller.setupGame();
            if (game.getCurrentPlayingPlayer().isAI()) {
                controller.playAITurn();
            }
            Control::ConsoleInput ci(controller);
            return;
        }
    }

    if(choice != 1){
        ConsoleViewer::getInstance().printMessage("Cette option n'est pas encore implémentée.");
        return;
    }

    Core::Game game;
    int numberPlayer = 0;
    while(true){
        std::cout << "[Choix] Combien de joueurs vont jouer (2-6) > ";
        if(!(std::cin >> numberPlayer)){
            if(std::cin.eof()){
                return;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Saisie invalide. Entrez un nombre entre 2 et 6.\n";
            continue;
        }

        if(numberPlayer >= 2 && numberPlayer <= 6){
            break;
        }

        std::cout << "Le nombre de joueurs doit être compris entre 2 et 6.\n";
    }

    for(int i = 0; i < numberPlayer; ++i){
        std::string name;
        std::cout << "Nom du " << (i + 1) << "ème joueur > ";
        if(!(std::cin >> name)){
            return;
        }

        game.addPlayer(Core::Player(name));
    }

    // Les saisies formatées laissent le retour à la ligne à consommer avant getline().
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    Control::Controller controller(game, ConsoleViewer::getInstance());
    controller.setupGame();
    Control::ConsoleInput ci(controller);
}

namespace {
    const Core::Face& visibleFace(const Core::RessourceCard& card) {
    return const_cast<Core::RessourceCard&>(card).getVisibleFace();   // TODO : version const
}

// Coin d'une carte qui fait face à une case voisine, dans la direction (dx, dy) = ±1
Utils::SlotPosition facingCorner(int dx, int dy) {
    using Utils::SlotPosition;
    if (dy > 0) return dx < 0 ? SlotPosition::TopLeft    : SlotPosition::TopRight;
    return            dx < 0 ? SlotPosition::BottomLeft : SlotPosition::BottomRight;
}

    std::string ressourceCode(Utils::Ressource r) {
        switch (r) {
        case Utils::Ressource::Empty:      return "--";
        case Utils::Ressource::Vegetal:    return "Ve";
        case Utils::Ressource::Animal:     return "An";
        case Utils::Ressource::Champignon: return "Fo";
        case Utils::Ressource::Insecte:    return "In";
        case Utils::Ressource::Feather:    return "Pl";
        case Utils::Ressource::Ink:        return "En";
        case Utils::Ressource::Tome:       return "Ma"; //manuscrit
        }
        return "??";
    }

    //contenu dun coin
    std::string corner(const Core::Face& face, Utils::SlotPosition sp) {
        const auto& borders = face.getBorders();
        auto it = borders.find(sp);
        if (it == borders.end()) return "##";   //impossible de poser dessus
        return ressourceCode(it->second);
    }


    std::string centered(const std::string& s, size_t width) {
        if (s.size() >= width) return s.substr(0, width);
        size_t left = (width - s.size()) / 2;
        return std::string(left, ' ') + s + std::string(width - s.size() - left, ' ');
    }

    void addCardLine(std::vector<std::string>& lines, const std::string& content) {
        lines.push_back("|" + centered(content, 11) + "|");
    }

    std::string domaineCode(Utils::Domaine domaine) {
        switch (domaine) {
            case Utils::Domaine::Champignon: return "Fo";
            case Utils::Domaine::Animal:     return "An";
            case Utils::Domaine::Insecte:    return "In";
            case Utils::Domaine::Vegetal:    return "Ve";
            default:                         return "##";
        }
    }

    std::string domaineColor(Utils::Domaine d) {
        switch (d) {
        case Utils::Domaine::Champignon: return "\033[31m";
        case Utils::Domaine::Animal:     return "\033[34m";
        case Utils::Domaine::Insecte:    return "\033[35m";
        case Utils::Domaine::Vegetal:    return "\033[32m";
        default:                         return "";
        }
    }

    std::vector<std::string> cardLines(const Core::Card& card) {
        using Utils::SlotPosition;
        const bool ressource = dynamic_cast<const Core::RessourceCard*>(&card) != nullptr;
        const bool golden = dynamic_cast<const Core::GoldenCard*>(&card) != nullptr;
        const bool objective = dynamic_cast<const Core::ObjectiveCard*>(&card) != nullptr;
        std::string border;
        if(golden){
            border = "#===========#";
        }
        else if(ressource){
            border = "+-----------+";
        }
        else if(objective){
            border = "+~~~~~~~~~~~+";
        }

        const Core::RessourceCard* _r = dynamic_cast<const Core::RessourceCard*>(&card);
        const Core::ObjectiveCard* _g = dynamic_cast<const Core::ObjectiveCard*>(&card);
        
        if(_r){
            const std::string color = domaineColor(_r->getDomaine());
            const std::string reset = color.empty() ? "" : "\033[0m";
            const std::string coloredBorder = color + border + reset;
            const Core::Face& face = const_cast<Core::RessourceCard&>(*_r).getVisibleFace();

            std::string name = _r->getName().toStdString().substr(0, 6);
            name.resize(6, ' ');  // complète avec des espaces
            std::string center = "    ";
            auto it = face.getBorders().find(SlotPosition::Center);
            if (it != face.getBorders().end())
                center = "[" + ressourceCode(it->second) + "]";
            std::vector<std::string> lines;
            lines.push_back(coloredBorder);
            lines.push_back("|" + corner(face, SlotPosition::TopLeft)
                + "   " + std::to_string(face.getScore()) + "   "
                + corner(face, SlotPosition::TopRight) + "|");
                lines.push_back("|" + name + " " + center + "|");
                lines.push_back("|" + corner(face, SlotPosition::BottomLeft)
                + "       "
                + corner(face, SlotPosition::BottomRight) + "|");
            lines.push_back(coloredBorder);
            return lines;
        }

        if(_g){
            const Core::ScoreCondition& condition = _g->getScoreCondition();
            const unsigned int score = condition.getScore();

            std::vector<std::string> lines;

            if (const auto* pattern = dynamic_cast<const Core::ScoreConditionWithPattern*>(&condition)) {
                lines.push_back(border);
                addCardLine(lines, std::to_string(score) + " PTS");
                const auto& cells = pattern->getPattern();

                int minX = 0, maxX = 0, minY = 0, maxY = 0;
                bool first = true;
                for (const auto& cell : cells) {
                    const Utils::Vector2i& pos = cell.first;
                    if (first) {
                        minX = maxX = pos.x;
                        minY = maxY = pos.y;
                        first = false;
                    } else {
                        minX = std::min(minX, pos.x);
                        maxX = std::max(maxX, pos.x);
                        minY = std::min(minY, pos.y);
                        maxY = std::max(maxY, pos.y);
                    }
                }

                if (!first) {
                    for (int y = maxY; y >= minY; --y) {
                        std::string row;
                        for (int x = minX; x <= maxX; ++x) {
                            if (x > minX) row += " ";
                            const auto it = cells.find(Utils::Vector2i{x, y});
                            row += it != cells.end() ? domaineCode(it->second) : std::string("  ");
                        }
                        addCardLine(lines, row);
                    }
                }
                lines.push_back(border);
            }
            else if (const auto* multi = dynamic_cast<const Core::ScoreConditionWithMultipleObject*>(&condition)) {
                lines.push_back(border);
                const std::string code = "[" + ressourceCode(multi->getObj()) + "]";
                addCardLine(lines, std::to_string(score));
                addCardLine(lines, "PTS/");
                addCardLine(lines, std::to_string(multi->getNumber()) + code);
                lines.push_back(border);
            }
            else if (const auto* differents = dynamic_cast<const Core::ScoreConditionWithDifferentsObject*>(&condition)) {
                lines.push_back(border);
                for (const Core::ScoreConditionWithObject& o : differents->getObjects()) {
                    addCardLine(lines, std::to_string(o.getScore()));
                    addCardLine(lines, "");
                    addCardLine(lines, "PTS par");
                    addCardLine(lines, "[" + ressourceCode(o.getObj()) + "]");
                }
                lines.push_back(border);
            }
            else if (const auto* single = dynamic_cast<const Core::ScoreConditionWithObject*>(&condition)) {
                addCardLine(lines, std::to_string(score));
                addCardLine(lines, "");
                addCardLine(lines, "PTS par");
                addCardLine(lines, "[" + ressourceCode(single->getObj()) + "]");
                lines.push_back(border);
            }
            else if (dynamic_cast<const Core::ScoreConditionWithBorder*>(&condition)) {
                addCardLine(lines, std::to_string(score) + "PTS");
                addCardLine(lines, "");
                addCardLine(lines, "Par coins");
                addCardLine(lines, "Recouvert");
                lines.push_back(border);
            }

            return lines;
        }

        return {};
    }

    
    std::vector<std::string> cardBackLines(const Core::RessourceCard& card) {
        using Utils::SlotPosition;

                const bool golden =
            dynamic_cast<const Core::GoldenCard*>(&card) != nullptr;

        const std::string color = domaineColor(card.getDomaine());
        const std::string reset = color.empty() ? "" : "\033[0m";
        const std::string border = color + (golden ? "#===========#" : "+-----------+") + reset;

        // Lecture du véritable verso, sans retourner la carte.
        const Core::Face& face = card.getFace(1);

        std::string name = card.getName().toStdString().substr(0, 6);
        name.resize(6, ' ');

        std::string center = "    ";
        auto it = face.getBorders().find(SlotPosition::Center);

        if (it != face.getBorders().end()) {
            center = "[" + ressourceCode(it->second) + "]";
        }

        std::vector<std::string> lines;

        lines.push_back(border);

        lines.push_back("|" + corner(face, SlotPosition::TopLeft)
            + "   " + std::to_string(face.getScore()) + "   "
            + corner(face, SlotPosition::TopRight) + "|");

        lines.push_back("|" + name + " " + center + "|");

        lines.push_back("|" + corner(face, SlotPosition::BottomLeft)
            + "       "
            + corner(face, SlotPosition::BottomRight) + "|");

        lines.push_back(border);

        return lines;
    }


    // emplacement libre, avec sa position 
    std::vector<std::string> slotLines(const Utils::Vector2i& pos) {
        std::string label = "(" + std::to_string(pos.x) + "," + std::to_string(pos.y) + ")";
        std::vector<std::string> lines;
        lines.push_back("+ - - - - - +");
        lines.push_back("|           |");
        lines.push_back("|" + centered(label, 11) + "|");
        lines.push_back("|           |");
        lines.push_back("+ - - - - - +");
        return lines;
    }

    void printLegend() {
    std::cout << "Legende :\n"
              << "  Ressources : Ve Vegetal | An Animal | Fo Fongique | In Insecte\n"
              << "  Objets     : Pl Plume | En Encrier | Ma Manuscrit\n"
              << "  Cartes     : -- coin vide | ## pas de coin | [..] centre | #===# dorure\n";
    }
}




void ConsoleViewer::printCard(const Core::Card& card){
    std::cout << "Card: " << card.getName().toStdString() << "\n";
}

void ConsoleViewer::printCard(const Core::RessourceCard& card){
    for (const auto& line : cardLines(card))
        std::cout << line << "\n";
}

//si on veut les afficher ne meme temps, plus simple pour jouer avec board
void ConsoleViewer::printCards(const std::vector<const Core::Card*>& cards) {
    if (cards.empty()) return;

    std::vector<std::vector<std::string>> all;
    size_t height = 0;
    for (const auto* card : cards) {
        all.push_back(cardLines(*card));
        height = std::max(height, all.back().size());
    }

    for (size_t row = 0; row < height; row++) {
        for (const auto& lines : all)
            std::cout << (row < lines.size() ? lines[row] : std::string(13, ' ')) << " ";
        std::cout << "\n";
    }
}

void ConsoleViewer::printHand(const Core::Player& player) {
    const auto& hand = player.getHand();

    std::cout << "Main de " << player.getName() << " :\n";
    if (hand.empty()) {
        std::cout << "  (vide)\n";
        return;
    }

    std::vector<const Core::Card*> cartes;
    for (const Core::Card* c : hand) {
        if (auto* r = dynamic_cast<const Core::Card*>(c))
            cartes.push_back(r);
    }
    printCards(cartes);

    // numéros sous les cartes
    for (size_t i = 0; i < cartes.size(); i++) {
        std::string label = "[" + std::to_string(i + 1) + "]";
        std::cout << std::string(5, ' ') << label
                  << std::string(14 - 5 - label.size(), ' ');
    }
    std::cout << "\n";
    printLegend();
}

void ConsoleViewer::showScore(const Core::Player& player) {
    std::cout << player.getName() << " : " << player.getScore() << " point(s)\n";
}

void ConsoleViewer::printBoard(const Core::Player& player, const Utils::Vector2i* center) {
    using Utils::Vector2i;
    // TODO : demander des  const de getBoard() et getCards()
    const auto& raw = const_cast<Core::Player&>(player).getBoard().getCards();
    std::map<Vector2i, const Core::RessourceCard*> cards;
    for (const auto& kv : raw)
        if (kv.second) cards[kv.first] = kv.second;

    std::cout << "=== Plateau de " << player.getName()
              << " === Score : " << player.getScore()
              << " | Cartes posees : " << cards.size() << "\n";

    if (cards.empty()) {
        std::cout << "  (plateau vide)\n";
        return;
    }

        // Cases candidates : en diagonale d'une carte posée, encore vides
    std::set<Vector2i> candidates;
    for (const auto& kv : cards) {
        for (int dx : {-1, 1})
            for (int dy : {-1, 1}) {
                Vector2i n{kv.first.x + dx, kv.first.y + dy};
                if (cards.find(n) == cards.end())
                    candidates.insert(n);
            }
    }

    // Emplacements libres : le coin en face de chaque carte voisine doit exister
    std::set<Vector2i> freeSlots;
    for (const auto& n : candidates) {
        bool ok = true;
        for (int dx : {-1, 1})
            for (int dy : {-1, 1}) {
                auto it = cards.find(Vector2i{n.x + dx, n.y + dy});
                if (it == cards.end()) continue;
                const auto& borders = visibleFace(*it->second).getBorders();
                if (borders.find(facingCorner(-dx, -dy)) == borders.end())
                    ok = false;   // pas de coin en face : impossible de poser ici
            }
        if (ok) freeSlots.insert(n);
    }

    // Limites de la grille a afficher
    int minX = cards.begin()->first.x, maxX = minX;
    int minY = cards.begin()->first.y, maxY = minY;
    auto extend = [&](const Vector2i& p) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    };
    for (const auto& kv : cards) extend(kv.first);
    for (const auto& p : freeSlots) extend(p);

    const int fullMinX = minX, fullMaxX = maxX, fullMinY = minY, fullMaxY = maxY;
    constexpr int HALF = 2;
    const bool tooWide = maxX - minX > 2 * HALF;
    const bool tooTall = maxY - minY > 2 * HALF;
    const bool cropped = center || tooWide || tooTall;
    const Vector2i mid{(minX + maxX) / 2, (minY + maxY) / 2};
    const Vector2i c = center ? *center : mid;
    if (center || tooWide) { minX = c.x - HALF; maxX = c.x + HALF; }
    if (center || tooTall) { minY = c.y - HALF; maxY = c.y + HALF; }

    // En-tete des colonnes
    std::cout << "     ";
    for (int x = minX; x <= maxX; x++)
        std::cout << centered("x=" + std::to_string(x), 13) << " ";
    std::cout << "\n";

    // De y max (haut) a y min (bas)
    for (int y = maxY; y >= minY; y--) {
        std::vector<std::vector<std::string>> row;
        for (int x = minX; x <= maxX; x++) {
            Vector2i p{x, y};
            auto it = cards.find(p);
            if (it != cards.end())
                row.push_back(cardLines(*it->second));
            else if (freeSlots.count(p))
                row.push_back(slotLines(p));
            else
                row.push_back(std::vector<std::string>(5, std::string(13, ' ')));
        }
        for (size_t line = 0; line < 5; line++) {
            if (line == 2) std::cout << "y=" << std::setw(2) << y << " ";
            else           std::cout << "     ";
            for (const auto& cell : row) std::cout << cell[line] << " ";
            std::cout << "\n";
        }
    }
    if (cropped)
        std::cout << "Vue partielle : x=" << minX << ".." << maxX << ", y=" << minY << ".." << maxY
                  << " (plateau : x=" << fullMinX << ".." << fullMaxX << ", y=" << fullMinY << ".." << fullMaxY
                  << ") - 'plateau <x> <y>' pour deplacer la vue\n";
    printLegend();
}

Control::Request ConsoleViewer::readRequest() {
    std::cout << "> ";
    std::string line;
    if (!std::getline(std::cin, line)) {       // fin de l'entree ctrl d
        Control::Request r;
        r.type = Control::ActionType::Quit;
        return r;
    }
    return Control::parseCommand(line);
}
void ConsoleViewer::printPiles(Core::Pile& ressourcePile,
                               Core::Pile& goldenPile,
                               Core::Pile& objectivePile) {

    std::vector<std::vector<std::string>> all;

    // Pile Ressource
    if (!ressourcePile.isEmpty()) {
        const Core::Card& card = ressourcePile.ShowTopCard();
        const auto* resourceCard =
            dynamic_cast<const Core::RessourceCard*>(&card);

        if (resourceCard)
            all.push_back(cardBackLines(*resourceCard));
    }

    // Pile Or
    if (!goldenPile.isEmpty()) {
        const Core::Card& card = goldenPile.ShowTopCard();
        const auto* goldenCard =
            dynamic_cast<const Core::RessourceCard*>(&card);

        if (goldenCard)
            all.push_back(cardBackLines(*goldenCard));
    }

    // Pile Objectif : verso générique
    if (!objectivePile.isEmpty()) {
        all.push_back({
            "+-----------+",
            "|           |",
            "|  OBJECTIF |",
            "|     ?     |",
            "+-----------+"
        });
    }

    if (all.empty()) {
        std::cout << "Toutes les piles sont vides.\n";
        return;
    }

    std::cout << "\n========== PILES DISPONIBLES ==========\n";

    for (size_t row = 0; row < 5; ++row) {
        for (const auto& lines : all) {
            std::cout << lines[row] << "   ";
        }
        std::cout << "\n";
    }

    std::cout << "Ressource : " << ressourcePile.getCount()
              << " | Or : " << goldenPile.getCount()
              << " | Objectif : " << objectivePile.getCount()
              << "\n\n";
}
void ConsoleViewer::printMarket(
    const Core::RessourceCard* resource1,
    const Core::RessourceCard* resource2,
    const Core::GoldenCard* golden1,
    const Core::GoldenCard* golden2
) {
    std::vector<std::vector<std::string>> all;

    const Core::RessourceCard* cards[] = {
        resource1, resource2, golden1, golden2
    };

    for (const auto* card : cards) {
        if (card)
            all.push_back(cardLines(*card));
        else
            all.push_back({
                "+-----------+",
                "|           |",
                "|   VIDE    |",
                "|           |",
                "+-----------+"
            });
    }

    std::cout << "\n========== MARCHE DES CARTES ==========\n";

    for (std::size_t row = 0; row < 5; ++row) {
        for (const auto& lines : all)
            std::cout << lines[row] << "   ";
        std::cout << "\n";
    }

    std::cout << "     [R1]              [R2]              [D1]              [D2]\n";
    std::cout << "   Ressource 1       Ressource 2        Dorure 1          Dorure 2\n\n";
}
void ConsoleViewer::printHelp() {
    std::cout << "Commandes :\n"
              << "  poser <n carte> <x=0> <y=0> (valeur par defaut 0 0) | ex : poser 2 -1 1\n"
              << "  piocher <ressource|dorure>    |  ex : piocher ressource\n"
              << "  shop <ressource|dorure> <1|2>  prendre une carte du marche\n"
              << "  plateau [<x> <y>]                       ex : plateau 2 0 (vue autour de x=2, y=0)\n"
              << "  sauvegarder <nom>\n"
              << "  main | shop | score | aide | quitter\n";
}
void ConsoleViewer::printCommonObjectives(
    const Core::ObjectiveCard* objective1,
    const Core::ObjectiveCard* objective2,
    const std::string& heading,
    const std::string& label1,
    const std::string& label2
){
    auto makeObjectiveLines = [](const Core::ObjectiveCard* objective) {
        const std::string border = "+-----------+";

        if (!objective) {
            return std::vector<std::string>{
                border,
                "|           |",
                "|   VIDE    |",
                "|           |",
                border
            };
        }

        std::vector<std::string> lines;
        const QJsonObject json = objective->toJson();
        const QJsonObject condition = json.value("objective").toObject();

        auto addLine = [&lines](const std::string& content) {
            lines.push_back("|" + centered(content, 11) + "|");
        };

        // Première ligne : identifiant de la carte.
        lines.push_back(border);
        addLine(json.value("name").toString().toStdString());

        // Objectif basé sur une quantité d'objets.
        if (condition.contains("quantity") && condition.contains("obj")) {

            const auto resource = static_cast<Utils::Ressource>(
                condition.value("obj").toInt()
            );

            const int quantity = condition.value("quantity").toInt();

            addLine("[" + ressourceCode(resource) + "] x"
                    + std::to_string(quantity));
        }

        // Objectif basé sur un motif.
        else if (condition.contains("pattern")) {

            const QJsonObject pattern =
                condition.value("pattern").toObject();

            struct PatternCell {
                int x;
                int y;
                std::string symbol;
            };

            std::vector<PatternCell> cells;

            int minX = 0, maxX = 0;
            int minY = 0, maxY = 0;
            bool first = true;

            auto domaineCode = [](int value) {
                switch (static_cast<Utils::Domaine>(value)) {
                    case Utils::Domaine::Champignon: return std::string("Fo");
                    case Utils::Domaine::Animal:      return std::string("An");
                    case Utils::Domaine::Insecte:     return std::string("In");
                    case Utils::Domaine::Vegetal:     return std::string("Ve");
                    default:                          return std::string("??");
                }
            };

            for (auto it = pattern.constBegin();
                 it != pattern.constEnd(); ++it) {

                const QString key = it.key();
                const int comma = key.indexOf(',');

                if (comma < 0)
                    continue;

                bool okX = false;
                bool okY = false;

                const int x = key.left(comma).toInt(&okX);
                const int y = key.mid(comma + 1).toInt(&okY);

                if (!okX || !okY)
                    continue;

                if (first) {
                    minX = maxX = x;
                    minY = maxY = y;
                    first = false;
                }
                else {
                    minX = std::min(minX, x);
                    maxX = std::max(maxX, x);
                    minY = std::min(minY, y);
                    maxY = std::max(maxY, y);
                }

                cells.push_back({
                    x,
                    y,
                    domaineCode(it.value().toInt())
                });
            }

            // Représentation du motif selon ses coordonnées.
            if (!cells.empty()) {
                for (int y = maxY; y >= minY; --y) {

                    std::string row;

                    for (int x = minX; x <= maxX; ++x) {
                        if (x > minX)
                            row += " ";

                        std::string symbol = "  ";

                        for (const auto& cell : cells) {
                            if (cell.x == x && cell.y == y) {
                                symbol = cell.symbol;
                                break;
                            }
                        }

                        row += symbol;
                    }

                    addLine(row);
                }
            }
        }

        // Autres types de conditions.
        else if (condition.contains("onBorder")) {
            addLine("BORDURE");
        }
        else if (condition.contains("objects")) {
            addLine("COMBINAISON");
        }
        else if (condition.contains("obj")) {
            const auto resource = static_cast<Utils::Ressource>(
                condition.value("obj").toInt()
            );
            addLine("[" + ressourceCode(resource) + "]");
        }

        // Nombre de points.
        addLine(std::to_string(condition.value("score").toInt()) + " PTS");

        lines.push_back(border);

        return lines;
    };

    auto first = makeObjectiveLines(objective1);

    // Si le deuxième objectif est nul, afficher un seul objectif secret.
    if (objective2 == nullptr) {
        std::cout << "\n========== OBJECTIF SECRET ==========\n";

        for (const auto& line : first) {
            std::cout << line << "\n";
        }

        
        return;
    }

    auto second = makeObjectiveLines(objective2);

    const std::size_t height =
        first.size() > second.size() ? first.size() : second.size();

    // Aligner les deux cartes en conservant leurs bordures.
    while (first.size() < height)
        first.insert(first.end() - 1, "|           |");

    while (second.size() < height)
        second.insert(second.end() - 1, "|           |");

    std::cout << "\n========== " << heading << " ==========\n";

    for (std::size_t row = 0; row < height; ++row) {
        std::cout << first[row] << "   " << second[row] << "\n";
    }

    std::cout << centered(label1, 13)
          << "   "
          << centered(label2, 13)
          << "\n\n";
}
void ConsoleViewer::printInitialHandWithObjectives(
    const Core::Player& player,
    const Core::ObjectiveCard& objective1,
    const Core::ObjectiveCard& objective2
) {
    // Afficher les quatre cartes jouables.
    printHand(player);

    // Afficher les deux objectifs proposés.
    printCommonObjectives(
        &objective1,
        &objective2,
        "OBJECTIFS SECRETS PROPOSES",
        "Objectif 1",
        "Objectif 2"
    );

    std::cout
        << "Vous devez conserver un seul objectif.\n"
        << "Tapez : objectif 1 ou objectif 2\n";
}
void ConsoleViewer::printSecretObjective(
    const Core::ObjectiveCard& objective
) {
    printCommonObjectives(&objective, nullptr);
}
void ConsoleViewer::printMessage(const std::string& msg) {
    std::cout << msg << "\n";
}

void ConsoleViewer::clearScreen() {
#ifdef __linux__
    system("clear");
#else
    system("cls");
#endif
}
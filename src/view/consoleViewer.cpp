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
        std::cout << "2. Commencer une partie contre l'ordinateur (pas implémenter)" << std::endl;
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
        Control::Controller controller(*game);
        Control::ConsoleInput ci(controller);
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

    Control::Controller controller(game);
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


    std::vector<std::string> cardLines(const Core::RessourceCard& card) {
        using Utils::SlotPosition;
        const bool golden = dynamic_cast<const Core::GoldenCard*>(&card) != nullptr;
    const std::string border = golden ? "#===========#" : "+-----------+";
        const Core::Face& face =
    const_cast<Core::RessourceCard&>(card).getVisibleFace();

        std::string name = card.getName().toStdString().substr(0, 6);
        name.resize(6, ' ');  // complète avec des espaces
        std::string center = "    ";
        auto it = face.getBorders().find(SlotPosition::Center);
        if (it != face.getBorders().end())
            center = "[" + ressourceCode(it->second) + "]";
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
    std::string centered(const std::string& s, size_t width) {
    if (s.size() >= width) return s.substr(0, width);
    size_t left = (width - s.size()) / 2;
    return std::string(left, ' ') + s + std::string(width - s.size() - left, ' ');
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
              << "  Cartes     : -- coin vide | ## pas de coin | [..] centre | #===# doree\n";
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
void ConsoleViewer::printCards(const std::vector<const Core::RessourceCard*>& cards) {
    if (cards.empty()) return;

    std::vector<std::vector<std::string>> all;
    for (const auto* card : cards)
        all.push_back(cardLines(*card));

    for (size_t row = 0; row < all[0].size(); row++) {
        for (const auto& lines : all)
            std::cout << lines[row] << " ";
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

    std::vector<const Core::RessourceCard*> cartes;
    for (const Core::Card* c : hand) {
        if (auto* r = dynamic_cast<const Core::RessourceCard*>(c))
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

void ConsoleViewer::printHelp() {
    std::cout << "Commandes :\n"
              << "  poser <n carte> <x> <y>   ex : poser 2 verso -1 1\n"
              << "  piocher <ressource|doree> [1|2]         ex : piocher ressource\n"
              << "  plateau [<x> <y>]                       ex : plateau 2 0 (vue autour de x=2, y=0)\n"
              << "  sauvegarder <nom>\n"
              << "  main | score | aide | quitter\n";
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
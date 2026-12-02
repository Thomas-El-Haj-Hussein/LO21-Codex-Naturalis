#include <QApplication>
#include <QDebug>
#include <QMainWindow>
#include "card.h"
#include "face.h"
#include "json.h"
#include "generator.h"
#include "condition.h"
#include "game.h"
#include "consoleViewer.h"
#include <string>
#include <iostream>

int main(int argc, char** argv){


    for(int i=1; i<argc; i++){
        if(string(argv[i]) == "-e" || string(argv[i]) == "--editor")
        {
            Tools::CardGenerator();
        }
    }

    // Création d'une face
    Core::Face f(1);

    // Ajouts de coins
    f.AddSlot(Utils::SlotPosition::TopLeft,Utils::Ressource::Feather);
    f.AddSlot(Utils::SlotPosition::TopRight,Utils::Ressource::Empty);

    Core::Face f2(0);

    f2.AddSlot(Utils::SlotPosition::BottomLeft,Utils::Ressource::Champignon);
    f2.AddSlot(Utils::SlotPosition::TopRight,Utils::Ressource::Animal);
    f2.AddSlot(Utils::SlotPosition::TopLeft,Utils::Ressource::Champignon);
    
    Core::FaceWithCondition fSecond(3);

    fSecond.AddSlot(Utils::SlotPosition::TopLeft,Utils::Ressource::Animal);
    fSecond.AddSlot(Utils::SlotPosition::BottomLeft,Utils::Ressource::Champignon);
    fSecond.AddSlot(Utils::SlotPosition::TopRight,Utils::Ressource::Animal);
    fSecond.ModifyScoreCondition<Core::ScoreConditionWithBorder>(Core::ScoreConditionWithBorder(2));
    fSecond.AddCondition(3,Utils::Ressource::Animal);

    const QString name = "S-Chicken";
    const QString nameSecond = "Bear";
    const QString nameObjective = "Determination";

    Core::RessourceCard r(name,Utils::Domaine::None,f,f2);
    Core::GoldenCard rg(nameSecond,Utils::Domaine::Animal,fSecond);
    Core::ObjectiveCard robj(nameObjective,Core::ScoreConditionWithObject(3,Utils::Ressource::Animal));
    
    Json::JsonHandler::getInstance()->WriteCard(r,name, "starter");
    Json::JsonHandler::getInstance()->WriteCard(rg,nameSecond, "doree");
    Json::JsonHandler::getInstance()->WriteCard(robj,nameObjective, "objectives");
    auto c = Json::JsonHandler::getInstance()->ReadCard(name, "starter");
    auto cSecond = Json::JsonHandler::getInstance()->ReadCard(nameSecond, "doree");
    auto cObjectif = Json::JsonHandler::getInstance()->ReadCard(nameObjective, "objectives");

    Loader::CardDatabase::getInstance();

    for(auto c : Loader::CardDatabase::getInstance()->getCards(Utils::CardType::Ressource)){
        auto* ressourceCard = dynamic_cast<Core::RessourceCard*>(c);
        ressourceCard->SetupAutoVerso();
        ressourceCard->Flip();
        qInfo() << (int)ressourceCard->getDomaine() << " | " << "Nom : " << ressourceCard->getName();
        qInfo() << "Nombre Ressource Animal : " << ressourceCard->getVisibleFace().getRessourceCount(Utils::Ressource::Animal);
    }

    for(auto c : Loader::CardDatabase::getInstance()->getCards(Utils::CardType::Golden)){
        auto* goldenCard = dynamic_cast<Core::GoldenCard*>(c);
        goldenCard->SetupAutoVerso();
        qInfo() << (int)goldenCard->getDomaine() << " | " << "Nom : " << goldenCard->getName();
        qInfo() << "Nombre Ressource Animal : " << goldenCard->getVisibleFace().getRessourceCount(Utils::Ressource::Animal);
    }

    Core::Game game;

	//tests console viewer

    auto& vue = View::ConsoleViewer::getInstance();
    Core::Player joueur("Bea");
    game.addPlayer(joueur);
    game.givePoints(joueur,4);
    joueur.addCardToHand(r);
    joueur.addCardToHand(rg);
    //joueur.removeCardFromHand("Vipere");
    joueur.playCardToBoard(r, {0,0}); // Joue la carte en (0,0)
    joueur.removeCardFromHand("Lion"); // test avec une carte qui n'existe pas
    vue.printHand(joueur);
    vue.showScore(game.getPlayer(joueur)); // Ou getPlayer("Bea")

    std::vector<const Core::RessourceCard*> cartes;
    for (auto* c : Loader::CardDatabase::getInstance()->getCards(Utils::CardType::Ressource)) {
        if (auto* r = dynamic_cast<Core::RessourceCard*>(c))
            cartes.push_back(r);
    }
    vue.printCards(cartes);

    // QT

    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("Codex Naturalis");
    window.resize(1280, 720);
    window.show();

    return app.exec();


}

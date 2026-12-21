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
#include "qtSetup.h"
#include "qtGameWindow.h"
#include <string>
#include <iostream>
#include <qtViewer.h>
#include <memory>

int main(int argc, char** argv){

    QApplication app(argc, argv);

    for(int i=1; i<argc; i++){
        if(string(argv[i]) == "-e" || string(argv[i]) == "--editor")
        {
            Tools::CardGenerator();
            return 0;
        }
        else if(string(argv[i]) == "-c" || string(argv[i]) == "--console"){
            View::ConsolerInitializer console;
            console.run();
            return 0;
        }
    }

    // QT

    QString choice = QtView::askGameToLoad();
    if(choice.isEmpty()){
        return 0;
    }

    std::unique_ptr<Core::Game> game;
    if(choice == "Nouvelle partie"){
        QtView::PlayerSetupDialog dialog;
        if(dialog.exec() != QDialog::Accepted){
            return 0;
        }
        game = std::make_unique<Core::Game>();
        QtView::addPlayersToGame(*game, dialog.getNames());
    }
    else{
        game.reset(Json::JsonHandler::getInstance()->ReadGame(choice));
    }

    QtView::GameWindow window(*game);
    Control::Controller controller(*game, window);
    if(choice == "Nouvelle partie"){
        controller.setupGame();
    }
    
    window.setController(&controller);
    window.show();

    return app.exec();


}

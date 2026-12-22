#include <QApplication>
#include <QDebug>
#include <QMainWindow>
#include <QMessageBox>
#include <memory>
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

    QtView::PlayerSetupDialog dialog;
    if(dialog.exec() != QDialog::Accepted){
        return 0;
    }
    const bool loading = !dialog.getLoadedFilePath().isEmpty();
    std::unique_ptr<Core::Game> gamePtr;
    if(loading){
        try{
            gamePtr.reset(Json::JsonHandler::getInstance()->ReadGameFromFile(dialog.getLoadedFilePath()));
        }
        catch(...){
            gamePtr.reset();
        }
        if(!gamePtr){
            QMessageBox::critical(nullptr, "Erreur", "Impossible de charger la sauvegarde.");
            return 1;
        }
    }
    else{
        gamePtr = std::make_unique<Core::Game>();
        QtView::addPlayersToGame(*gamePtr, dialog.getNames());
    }
    Core::Game& game = *gamePtr;

    QtView::GameWindow window(game);
    Control::ControllerWithAI controller(game, window);
    if(!loading){
        controller.setupGame();
    }

    window.setController(&controller);
    window.show();

    return app.exec();


}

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
            return 0;
        }
        else if(string(argv[i]) == "-c" || string(argv[i]) == "--console"){
            View::ConsolerInitializer console;
            console.run();
            return 0;
        }
    }
    
    // QT

    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("Codex Naturalis");
    window.resize(1280, 720);
    window.show();

    return app.exec();


}

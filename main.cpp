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
#include <qtViewer.h>

int main(int argc, char** argv){
    cout <<"help";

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

    QWidget window;

    window.setWindowTitle("Codex Naturalis");
    window.resize(800, 600);

    QtView::QtViewer qt = QtView::QtViewer(&window);

    qt.run();


    return app.exec();


}

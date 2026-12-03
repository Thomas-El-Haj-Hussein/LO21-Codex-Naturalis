#include "input.h"
#include <iostream>
#include "consoleViewer.h"

using namespace Control;

ConsoleInput::ConsoleInput::ConsoleInput(Controller& ctrl) : controller(ctrl), inGame(true) {
    string line;
    while(inGame){
        std::cin >> line;
        Request r = View::ConsoleViewer::getInstance().readRequest();
        controller.inform(r);
        
    }
}
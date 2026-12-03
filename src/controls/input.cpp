#include "input.h"
#include <iostream>
#include "consoleViewer.h"

using namespace Control;

ConsoleInput::ConsoleInput::ConsoleInput(Controller& ctrl) : controller(ctrl), inGame(true) {
    while(inGame){
        Request r = View::ConsoleViewer::getInstance().readRequest();
        controller.inform(r);
        
    }
}
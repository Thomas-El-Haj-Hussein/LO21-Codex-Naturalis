#include "input.h"
#include <iostream>

using namespace Control;

ConsoleInput::ConsoleInput::ConsoleInput(Controller& ctrl) : controller(ctrl), inGame(true) {
    string line;
    while(inGame){
        std::cin >> line;
        Request r = parseCommand(line);
        controller.inform(r);
    }
}
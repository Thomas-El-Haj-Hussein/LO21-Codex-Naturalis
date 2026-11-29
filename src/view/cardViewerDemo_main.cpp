#include "cardWidget.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QWidget>

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("Codex Naturalis - Card Viewer Demo");

    auto* layout = new QHBoxLayout(&window);

    View::CardViewData resourceData;
    resourceData.name = "Fox";
    resourceData.kingdom = View::CardKingdom::Animal;
    resourceData.frontImage = ":/cards/card.png";
    resourceData.backImage = ":/cards/card.png";

    View::CardViewData goldenData;
    goldenData.name = "Golden Bear";
    goldenData.kingdom = View::CardKingdom::Animal;
    goldenData.frontImage = ":/cards/card.png";
    goldenData.backImage = ":/cards/card.png";
    goldenData.faceDown = true;

    View::CardViewData starterData;
    starterData.name = "Starter";
    starterData.kingdom = View::CardKingdom::Starter;
    starterData.frontImage = ":/cards/card.png";
    starterData.backImage = ":/cards/card.png";

    auto* resourceCard = new View::CardWidget(resourceData, &window);
    auto* goldenCard = new View::CardWidget(goldenData, &window);
    auto* starterCard = new View::CardWidget(starterData, &window);
    layout->addWidget(resourceCard);
    layout->addWidget(goldenCard);
    layout->addWidget(starterCard);

    window.show();
    return app.exec();
}

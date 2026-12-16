#include <QApplication>
#include <QPushButton>
#include <QMessageBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QString>
#include <QWidget>
#include <QGridLayout>
#include <qtViewer.h>
#include <QObject>
#include <QDebug>
#include <json.h>
#include <game.h>
#include <array>
#include <utils.h>

QtView::CardLayout::CardLayout(QWidget *window, const Core::Face* face)
            : QFrame(window) // CardLayout a besoin d'hériter de QFrame pour pouvoir utiliser les mêmes méthodes que QWidget
        {

            QGridLayout *cardlayout = new QGridLayout(this); // le parent de QGridLayout est l'instance CardLayout elle-même

            this->setFrameStyle(QFrame::Box | QFrame::Plain);
            this->setLineWidth(10);
            this->setStyleSheet("background-color: rgb(9, 140, 0);");
            this->setFixedSize(280, 200);

            QString center, topleft, topright, bottomleft, bottomright = "";

            if (face->hasBorder(Utils::SlotPosition::Center)){ // if the border exists, we create the emoji
                center = Utils::domainEmojis.at(static_cast<size_t>(
                        face->getBorders().at(Utils::SlotPosition::Center)
                    ));
            }

            if (face->hasBorder(Utils::SlotPosition::TopLeft)){
                topleft = Utils::domainEmojis.at(static_cast<size_t>(
                        face->getBorders().at(Utils::SlotPosition::TopLeft)
                    ));
            }
            
            if (face->hasBorder(Utils::SlotPosition::TopRight)){
                topright = Utils::domainEmojis.at(static_cast<size_t>(
                        face->getBorders().at(Utils::SlotPosition::TopRight)
                    ));
            }
            
            if ((face->hasBorder(Utils::SlotPosition::BottomLeft))){
                bottomleft = Utils::domainEmojis.at(static_cast<size_t>(
                        face->getBorders().at(Utils::SlotPosition::BottomLeft)
                    ));
            }

            if ((face->hasBorder(Utils::SlotPosition::BottomRight))){
                bottomright = Utils::domainEmojis.at(static_cast<size_t>(
                        face->getBorders().at(Utils::SlotPosition::BottomRight)
                    ));
            }

            QLabel *label_center = new QLabel(center);
            QLabel *label_topleft = new QLabel(topleft);
            QLabel *label_topright = new QLabel(topright);
            QLabel *label_bottomleft = new QLabel(bottomleft);
            QLabel *label_bottomright = new QLabel(bottomright);

            label_center->setStyleSheet("font-size: 16pt;");
            label_topleft->setStyleSheet("font-size: 16pt;");
            label_topright->setStyleSheet("font-size: 16pt;");
            label_bottomleft->setStyleSheet("font-size: 16pt;");
            label_bottomright->setStyleSheet("font-size: 16pt;");

            QLabel *label_left = new QLabel("  |\n  |");
            QLabel *label_right = new QLabel("  |\n  |");
            QLabel *label_top = new QLabel("-----");
            QLabel *label_bottom = new QLabel("-----");

            cardlayout->addWidget(label_center, 1, 1);
            cardlayout->addWidget(label_topleft, 0, 0, Qt::AlignTop | Qt::AlignLeft);
            cardlayout->addWidget(label_topright, 0, 2, Qt::AlignTop | Qt::AlignRight);
            cardlayout->addWidget(label_bottomleft, 2, 0, Qt::AlignBottom | Qt::AlignLeft);
            cardlayout->addWidget(label_bottomright, 2, 2, Qt::AlignBottom | Qt::AlignRight);

            cardlayout->addWidget(label_left, 1, 0, Qt::AlignLeft);
            cardlayout->addWidget(label_right, 1, 2, Qt::AlignRight);
            cardlayout->addWidget(label_top, 0, 1, Qt::AlignTop);
            cardlayout->addWidget(label_bottom, 2, 1, Qt::AlignBottom);

            label_center->setAlignment(Qt::AlignCenter);
            label_left->setAlignment(Qt::AlignCenter);
            label_right->setAlignment(Qt::AlignCenter);
            label_top->setAlignment(Qt::AlignCenter);
            label_bottom->setAlignment(Qt::AlignCenter);

        };

void QtView::QtViewer::run(){
    
    qDebug() << "QtViewer::run() called";

    QPushButton* draw = new QPushButton("Draw a number", window);
    QLabel* number = new QLabel(window);

    QObject::connect(draw, &QPushButton::clicked, [number]() {
        number->setText("4");
    });

    Core::Game game;
    Core::Pile& pileressource = game.getPile(Utils::CardType::Ressource);
    std::unique_ptr<Core::Card> carduniqueptr = pileressource.PickCard();
    Core::RessourceCard* cardtest = dynamic_cast<Core::RessourceCard*>(carduniqueptr.get()); // C'est ressource du coup y'a aussi hidden à traiter

    QtView::CardLayout* card = new CardLayout(window, &cardtest->getFace());

    QVBoxLayout layout(window);
    layout.addWidget(number);
    layout.addWidget(draw);
    layout.addWidget(card);


    window->show();

}
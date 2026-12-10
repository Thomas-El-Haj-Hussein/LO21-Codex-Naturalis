#pragma once
#include "card.h"
#include "board.h"
#include "player.h"
#include "input.h"
#include <QGridLayout>
#include <QWidget>
#include <QLabel>
#include <QString>

namespace QtView {

    class QtViewer{
    private:
        QWidget* window;
        //void setupUI();

    public:
        QtViewer(QWidget* window) : window(window) {};
        void run();
    
    };


    class CardLayout : public QWidget{
    public:
        CardLayout(QWidget *window,
                const QString &center,
                const QString &topleft,
                const QString &topright,
                const QString &bottomleft,
                const QString &bottomright)
            : QWidget(window) // CardLayout a besoin d'hériter de QWidget pour pouvoir utiliser les mêmes méthodes que QWidget
        {

            QGridLayout *cardlayout = new QGridLayout(this); // le parent de QGridLayout est l'instance CardLayout elle-même

            QLabel *label_center = new QLabel(center);
            QLabel *label_topleft = new QLabel(topleft);
            QLabel *label_topright = new QLabel(topright);
            QLabel *label_bottomleft = new QLabel(bottomleft);
            QLabel *label_bottomright = new QLabel(bottomright);

            QLabel *label_left = new QLabel("  |\n  |");
            QLabel *label_right = new QLabel("  |\n  |");
            QLabel *label_top = new QLabel("-----");
            QLabel *label_bottom = new QLabel("-----");

            cardlayout->addWidget(label_center, 1, 1);
            cardlayout->addWidget(label_topleft, 0, 0);
            cardlayout->addWidget(label_topright, 0, 2);
            cardlayout->addWidget(label_bottomleft, 2, 0);
            cardlayout->addWidget(label_bottomright, 2, 2);

            cardlayout->addWidget(label_left, 1, 0);
            cardlayout->addWidget(label_right, 1, 2);
            cardlayout->addWidget(label_top, 0, 1);
            cardlayout->addWidget(label_bottom, 2, 1);

        }

    };
}
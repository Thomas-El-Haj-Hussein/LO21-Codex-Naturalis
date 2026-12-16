#pragma once
#include "card.h"
#include "board.h"
#include "player.h"
#include "input.h"
#include <QGridLayout>
#include <QWidget>
#include <QLabel>
#include <QString>
#include <QFrame>

namespace QtView {

    class QtViewer{
    private:
        QWidget* window;
        //void setupUI();

    public:
        QtViewer(QWidget* window) : window(window) {};
        void run();
    
    };


    class CardLayout : public QFrame{
    public:
        CardLayout(QWidget *window,
                const Core::Face *face);
        };
}
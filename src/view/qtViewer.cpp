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

void QtView::QtViewer::run(){
    qDebug() << "QtViewer::run() called";
    QPushButton* draw = new QPushButton("Draw a number", window);
    QLabel* number = new QLabel(window);

    QObject::connect(draw, &QPushButton::clicked, [number]() {
        number->setText("4");
    });

    QtView::CardLayout* card = new CardLayout(window, "🍄‍🟫", "🍄‍🟫", "🍄‍🟫", "🍄‍🟫", "🍄‍🟫");

    QVBoxLayout layout(window);
    layout.addWidget(number);
    layout.addWidget(draw);
    layout.addWidget(card);


    window->show();

}
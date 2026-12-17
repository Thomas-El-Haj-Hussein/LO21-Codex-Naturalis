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
#include <QGraphicsItem>


QtView::BorderLayout::BorderLayout(Utils::Ressource ressource ,QGraphicsItem *parent) : QGraphicsItem(parent){
    auto *bg = new QGraphicsRectItem(0, 0, 10, 10, this);
    bg->setBrush(Qt::black);
}


QtView::CardLayout::CardLayout(const Core::Card& card, int width, int height  ,QGraphicsItem *parent)
            : QGraphicsItem(parent) // CardLayout a besoin d'hériter de QFrame pour pouvoir utiliser les mêmes méthodes que QWidget
        {

            auto *bg = new QGraphicsRectItem(0, 0, width, height, this);

            const Core::RessourceCard* _r = dynamic_cast<const Core::RessourceCard*>(&card);

            if(_r){
                bg->setBrush(Utils::domainColorCodes.at((int)_r->getDomaine()));
                for(auto it = _r->getVisibleFace().getBorders().begin(); it != _r->getVisibleFace().getBorders().end(); it++){
                    switch(it->first){
                        case Utils::SlotPosition::TopLeft :
                            BorderLayout* bl = new BorderLayout(it->second,this);
                            break;
                    }
                }
            }
            else{
                bg->setBrush(Qt::white);
            }
            
        };
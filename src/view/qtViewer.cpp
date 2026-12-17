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
#include <QPainter>
#include <QDir>
#include <QGraphicsSimpleTextItem>


QtView::BorderLayout::BorderLayout(Utils::Ressource ressource, Utils::SlotPosition position, int cardWidth, int cardHeight, QGraphicsItem *parent)
    : QGraphicsItem(parent), ressource(ressource) {
    const float slotWidth = cardWidth / 4.0;
    const float slotHeight = cardHeight / 4.0;
    rect = QRectF(0, 0, slotWidth, slotHeight);

    switch(position){
        case Utils::SlotPosition::TopLeft :
            this->setPos(0, 0);
            break;
        case Utils::SlotPosition::TopRight :
            this->setPos(cardWidth - slotWidth, 0);
            break;
        case Utils::SlotPosition::BottomLeft :
            this->setPos(0, cardHeight - slotHeight);
            break;
        case Utils::SlotPosition::BottomRight :
            this->setPos(cardWidth - slotWidth, cardHeight - slotHeight);
            break;
        case Utils::SlotPosition::Center :
            this->setPos((cardWidth - slotWidth)/2, (cardHeight - slotHeight)/2);
            break;
    }

    if(ressource != Utils::Ressource::Empty){
        const QString path = QDir(Json::JsonHandler::GetAssetsDirectory()).filePath("icons/" + Utils::ressourceIconNames.at((int)ressource - 1));
        pixmap = QPixmap(path);
    }
}

void QtView::BorderLayout::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*){
    painter->fillRect(rect,Qt::white);

    painter->drawLine(rect.bottomLeft(),rect.bottomRight());
    painter->drawLine(rect.topLeft(),rect.topRight());
    painter->drawLine(rect.topLeft(),rect.bottomLeft());
    painter->drawLine(rect.topRight(),rect.bottomRight());

    if(ressource == Utils::Ressource::Empty){
        return;
    }

    if(pixmap.isNull()){
        return;
    }

    const QPixmap scaled = pixmap.scaled(rect.size().toSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    painter->drawPixmap(QPointF((rect.width() - scaled.width()) / 2, (rect.height() - scaled.height()) / 2), scaled);
}


QtView::CardLayout::CardLayout(const Core::Card& c, int width, int height  ,QGraphicsItem *parent)
            : QGraphicsItem(parent), card(c) // CardLayout a besoin d'hériter de QFrame pour pouvoir utiliser les mêmes méthodes que QWidget
        {

            auto *bg = new QGraphicsRectItem(0, 0, width, height, this);

            const Core::GoldenCard* _g = dynamic_cast<const Core::GoldenCard*>(&card);
            const Core::RessourceCard* _r = dynamic_cast<const Core::RessourceCard*>(&card);

            if(_g){
                // Maybe create Pixmap for every ressource in condition
            }
            if(_r){
                bg->setBrush(Utils::domainColorCodes.at((int)_r->getDomaine()));
                for(const auto& border : _r->getVisibleFace().getBorders()){
                    new BorderLayout(border.second, border.first, width, height, this);
                }
                QGraphicsSimpleTextItem* score = new QGraphicsSimpleTextItem(QString::number(_r->getVisibleFace().getScore()), this);
                score->setPos(width / 2 - score->boundingRect().width() / 2, height - score->boundingRect().height());
                score->setScale(1.15);
            }
            else{
                bg->setBrush(Qt::white);
            }
            
        };

void QtView::CardLayout::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*){
    
}
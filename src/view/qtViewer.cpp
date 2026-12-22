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
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <face.h>
#include <algorithm>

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
            const Core::ObjectiveCard* _o = dynamic_cast<const Core::ObjectiveCard*>(&card);

            if(_g){
                // Maybe create Pixmap for every ressource in condition
                //auto conditions = _g->getVisibleFace().get; à faire, utiliser dynamic cast pour récupérer la face visible, puis récupérer les conditions à l'aide de getConditions, ensuite itérer et récupérer ressource et quantité
                const auto* face = dynamic_cast<const Core::FaceWithCondition*>(&_g->getVisibleFace());
                

                if (face != nullptr){
                    const auto conditions = face->getConditions();
                    QGraphicsSimpleTextItem* conditionsText = new QGraphicsSimpleTextItem("", this);
                    QString tempText = "";

                        for (const auto& [resource, quantity] : conditions){
                            tempText += QString::number(quantity);
                            if (resource == Utils::Ressource::Champignon){
                                tempText += QString("x Champignon\n");
                            }
                            if (resource == Utils::Ressource::Animal){
                                tempText += QString("x Animal\n");
                            }
                            if (resource == Utils::Ressource::Insecte){
                                tempText += QString("x Insecte\n");
                            }
                            if (resource == Utils::Ressource::Vegetal){
                                tempText += QString("x Végétal\n");
                            }
                        }
                        

                        conditionsText->setText(tempText);
                        conditionsText->setPos(width / 2 - conditionsText->boundingRect().width() / 2, height - 60);
                        conditionsText->setScale(0.8);
                }

            }

            if(_r){
                bg->setBrush(Utils::domainColorCodes.at((int)_r->getDomaine()));
                for(const auto& border : _r->getVisibleFace().getBorders()){
                    new BorderLayout(border.second, border.first, width, height, this);
                }
                if (_r->getVisibleFace().getScore() != 0){
                    QGraphicsSimpleTextItem* score = new QGraphicsSimpleTextItem(QString::number(_r->getVisibleFace().getScore()), this);
                    score->setPos(width / 2 - score->boundingRect().width() / 2, 0);
                    score->setScale(1.15);
                }
            }

            if(_o){
                bg->setBrush(Qt::white);

                const Core::ScoreCondition& condition = _o->getScoreCondition();

                // Gets the real condition of the card
                const Core::ScoreConditionWithMultipleObject* multipleObjects = dynamic_cast<const Core::ScoreConditionWithMultipleObject*>(&condition);
                const Core::ScoreConditionWithDifferentsObject* differentObjects = dynamic_cast<const Core::ScoreConditionWithDifferentsObject*>(&condition);
                const Core::ScoreConditionWithPattern* pattern = dynamic_cast<const Core::ScoreConditionWithPattern*>(&condition);

                // Drawing the card depending on the condition
                if (multipleObjects){
                    int quantity = multipleObjects->getNumber();
                    int resource = static_cast<int>(multipleObjects->getObj());
                    QGraphicsSimpleTextItem* conditionTexte = new QGraphicsSimpleTextItem(QString::number(quantity) + "x " + Utils::ressourceNames.at(resource), this);
                    conditionTexte->setPos(
                        (width - conditionTexte->boundingRect().width()) / 2.0,
                        (height - conditionTexte->boundingRect().height()) / 2.0);
                    conditionTexte->setScale(1);

                }

                if (differentObjects){
                    // this card is unique in the game technically, that's why we don't need to use the Json of the card
                    QGraphicsSimpleTextItem* conditionTexte = new QGraphicsSimpleTextItem("Plume\nEncrier\nManuscript", this);
                    conditionTexte->setPos(
                        (width - conditionTexte->boundingRect().width()) / 2.0,
                        (height - conditionTexte->boundingRect().height()) / 2.0);
                    conditionTexte->setScale(1);
                    

                }

                if (pattern){
                    const int miniWidth = 24;
                    const int miniHeight = 16;
                    const int stepX = 18;
                    const int stepY = 11;

                    int minX = 0, maxX = 0, minY = 0, maxY = 0;
                    bool first = true;
                    for (const auto& [position, domaine] : pattern->getPattern()) {
                        if (first) {
                            minX = maxX = position.x;
                            minY = maxY = position.y;
                            first = false;
                        }
                        minX = std::min(minX, position.x);
                        maxX = std::max(maxX, position.x);
                        minY = std::min(minY, position.y);
                        maxY = std::max(maxY, position.y);
                    }

                    const int patternWidth = (maxX - minX) * stepX + miniWidth;
                    const int patternHeight = (maxY - minY) * stepY + miniHeight;
                    const int offsetX = (width - patternWidth) / 2;
                    const int offsetY = (height - 16 - patternHeight) / 2;

                    for (const auto& [position, domaine] : pattern->getPattern()) {
                        auto* rectangle = new QGraphicsRectItem(0, 0, miniWidth, miniHeight, this);
                        rectangle->setBrush(Utils::domainColorCodes.at(static_cast<size_t>(domaine)));
                        rectangle->setPos(offsetX + (position.x - minX) * stepX, offsetY + (maxY - position.y) * stepY);
                    }
                }

                // Just drawing the score at the top of the card
                QGraphicsSimpleTextItem* score = new QGraphicsSimpleTextItem(QString::number(_o->getScore()), this);
                score->setPos(width / 2 - score->boundingRect().width() / 2, 0);
                score->setScale(1.15);
            }
            
        };

void QtView::CardLayout::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*){
    
}
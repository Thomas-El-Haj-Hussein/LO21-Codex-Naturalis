#pragma once
#include "card.h"
#include "board.h"
#include "player.h"
#include "input.h"
#include <QGridLayout>
#include <QWidget>
#include <QLabel>
#include <QString>
#include <QGraphicsItem>
#include <QSet>
#include <QPixmap>

namespace QtView {

    class CardLayout : public QGraphicsItem {
        private:
            const Core::Card& card;
        public:
            explicit CardLayout(const Core::Card& card, int width, int height  ,QGraphicsItem *parent);

        QRectF boundingRect() const override {
        return childrenBoundingRect();
    }

        void paint(QPainter* painter, const QStyleOptionGraphicsItem* item, QWidget * w) override;
    };

    class BorderLayout : public QGraphicsItem {
        private:
            Utils::Ressource ressource;
            QRectF rect;
            QPixmap pixmap;
        
        public:
            explicit BorderLayout(Utils::Ressource ressource, Utils::SlotPosition position, int cardWidth, int cardHeight, QGraphicsItem *parent);

        QRectF boundingRect() const override {
        return rect;
    }

        void paint(QPainter* painter, const QStyleOptionGraphicsItem* item, QWidget * w) override;
    };
}
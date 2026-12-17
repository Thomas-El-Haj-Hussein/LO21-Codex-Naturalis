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

namespace QtView {

    class CardLayout : public QGraphicsItem {
        public:
            explicit CardLayout(const Core::Card& card, int width, int height  ,QGraphicsItem *parent);

        QRectF boundingRect() const override {
        return childrenBoundingRect();
    }

        void paint(QPainter* painter, const QStyleOptionGraphicsItem* item, QWidget * w) override {

        }
    };

    class BorderLayout : public QGraphicsItem {
        public:
            explicit BorderLayout(Utils::Ressource ressource ,QGraphicsItem *parent);

        QRectF boundingRect() const override {
        return childrenBoundingRect();
    }

        void paint(QPainter* painter, const QStyleOptionGraphicsItem* item, QWidget * w) override {

        }
    };
}
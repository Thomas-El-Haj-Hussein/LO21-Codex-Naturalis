#include "cardWidget.h"

#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace View {

    CardWidget::CardWidget(const CardViewData& cardData, QWidget* parent)
        : QWidget(parent),
          data(cardData),
          frontPixmap(cardData.frontImage),
          backPixmap(cardData.backImage) {
        const QPixmap& referencePixmap = frontPixmap.isNull() ? backPixmap : frontPixmap;
        const QSize referenceSize = referencePixmap.isNull()
            ? QSize(215, 141)
            : referencePixmap.size();
        const qreal aspectRatio = static_cast<qreal>(referenceSize.width())
            / referenceSize.height();
        setMinimumSize(150, qRound(150 / aspectRatio));
    }

    QSize CardWidget::sizeHint() const {
        const QPixmap& referencePixmap = frontPixmap.isNull() ? backPixmap : frontPixmap;
        if (referencePixmap.isNull()) {
            return QSize(215, 141);
        }

        const int preferredWidth = 215;
        const qreal aspectRatio = static_cast<qreal>(referencePixmap.width())
            / referencePixmap.height();
        return QSize(preferredWidth, qRound(preferredWidth / aspectRatio));
    }

    void CardWidget::paintEvent(QPaintEvent*) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QRectF cardRect = QRectF(rect()).adjusted(1, 1, -1, -1);
        QPainterPath cardPath;
        cardPath.addRoundedRect(cardRect, 8, 8);

        const QPixmap& pixmap = data.faceDown ? backPixmap : frontPixmap;
        if (pixmap.isNull()) {
            painter.fillPath(cardPath, QColor(145, 145, 145));
            painter.setPen(QColor(55, 55, 55));
            painter.drawText(cardRect, Qt::AlignCenter, QStringLiteral("Image manquante"));
        } else {
            painter.save();
            painter.setClipPath(cardPath);

            const qreal scale = std::min(cardRect.width() / pixmap.width(),
                                         cardRect.height() / pixmap.height());
            const QSizeF scaledSize(pixmap.width() * scale, pixmap.height() * scale);
            const QRectF imageRect(
                cardRect.center().x() - scaledSize.width() / 2,
                cardRect.center().y() - scaledSize.height() / 2,
                scaledSize.width(),
                scaledSize.height());
            painter.drawPixmap(imageRect, pixmap, pixmap.rect());
            painter.restore();
        }

        painter.setPen(QPen(QColor(55, 55, 55), 2));
        painter.drawPath(cardPath);
    }

    void CardWidget::mousePressEvent(QMouseEvent* event) {
        if (event->button() == Qt::LeftButton) {
            data.faceDown = !data.faceDown;
            update();
            event->accept();
            return;
        }

        QWidget::mousePressEvent(event);
    }
}

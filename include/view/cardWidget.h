#pragma once

#include <array>
#include <QPixmap>
#include <QString>
#include <QWidget>

class QMouseEvent;

namespace View {

    enum class CardKingdom {
        Vegetal,
        Animal,
        Fongique,
        Insecte,
        Starter
    };

    struct CardViewData {
        QString name;
        CardKingdom kingdom = CardKingdom::Starter;
        // Order: top-left, top-right, bottom-right, bottom-left.
        std::array<QString, 4> corners;
        int points = 0;
        QString cost;
        QString frontImage;
        QString backImage;
        bool faceDown = false;
    };

    class CardWidget : public QWidget {
        Q_OBJECT

    public:
        explicit CardWidget(const CardViewData& data, QWidget* parent = nullptr);
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;

    private:
        CardViewData data;
        QPixmap frontPixmap;
        QPixmap backPixmap;
    };
}

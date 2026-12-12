#pragma once
#include "game.h"
#include <QDialog>
#include <QSpinBox>
#include <QLineEdit>
#include <QFormLayout>
#include <string>
#include <vector>

namespace QtView {

    void addPlayersToGame(Core::Game& game, const std::vector<std::string>& names);

    class PlayerSetupDialog : public QDialog {
        private:
            QSpinBox* countBox;
            QFormLayout* namesLayout;
            std::vector<QLineEdit*> nameEdits;
            void updateNameFields(int count);
        public:
            explicit PlayerSetupDialog(QWidget* parent = nullptr);
            std::vector<std::string> getNames() const;
    };
}
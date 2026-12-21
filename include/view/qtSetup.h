#pragma once
#include "game.h"
#include <QDialog>
#include <QSpinBox>
#include <QLineEdit>
#include <QFormLayout>
#include <string>
#include <vector>
#include <QLabel>
#include <QPushButton>

namespace QtView {

    void addPlayersToGame(Core::Game& game, const std::vector<std::string>& names);
    QString askGameToLoad();
    
    class PlayerSetupDialog : public QDialog {
        private:
            QLabel* modeLabel; //enelve loption daccepter la creation de partie si pas valide
            QLabel* errorLabel;
            QSpinBox* countBox;
            QFormLayout* namesLayout;
            QPushButton* okButton;
            std::vector<QLineEdit*> nameEdits;
            void updateNameFields(int count);
            void validate();
        public:
            explicit PlayerSetupDialog(QWidget* parent = nullptr);
            std::vector<std::string> getNames() const;
    };
}
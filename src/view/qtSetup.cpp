#include "qtSetup.h"
#include "player.h"
#include <QVBoxLayout>
#include <QDialogButtonBox>

void QtView::addPlayersToGame(Core::Game& game, const std::vector<std::string>& names){
    for(const std::string& name : names){
        game.addPlayer(Core::Player(name));
    }
    if(names.size() == 1){
        game.addPlayer(Core::Player("Tybor", false));
    }
}

QtView::PlayerSetupDialog::PlayerSetupDialog(QWidget* parent) : QDialog(parent){
    setWindowTitle("Nouvelle partie");

    QVBoxLayout* layout = new QVBoxLayout(this);

    QFormLayout* countLayout = new QFormLayout();
    countBox = new QSpinBox();
    countBox->setRange(1, 4);
    countBox->setValue(2);
    countLayout->addRow("Nombre de joueurs :", countBox);
    layout->addLayout(countLayout);

    namesLayout = new QFormLayout();
    layout->addLayout(namesLayout);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(countBox, &QSpinBox::valueChanged, this, &PlayerSetupDialog::updateNameFields);

    updateNameFields(countBox->value());
}

void QtView::PlayerSetupDialog::updateNameFields(int count){
    while(static_cast<int>(nameEdits.size()) < count){
        QLineEdit* edit = new QLineEdit();
        nameEdits.push_back(edit);
        namesLayout->addRow(QString("Joueur %1 :").arg(nameEdits.size()), edit);
    }
    while(static_cast<int>(nameEdits.size()) > count){
        namesLayout->removeRow(namesLayout->rowCount() - 1);
        nameEdits.pop_back();
    }
}

std::vector<std::string> QtView::PlayerSetupDialog::getNames() const {
    std::vector<std::string> names;
    for(std::size_t i = 0; i < nameEdits.size(); ++i){
        QString name = nameEdits[i]->text().trimmed();
        if(name.isEmpty()){
            name = QString("Joueur%1").arg(i + 1);
        }
        names.push_back(name.toStdString());
    }
    return names;
}
#include "qtSetup.h"
#include "player.h"
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <set>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QComboBox>

void QtView::addPlayersToGame(Core::Game& game, const std::vector<std::string>& names){
    for(const std::string& name : names){
        game.addPlayer(Core::Player(name));
    }
    if(names.size() == 1){
        game.addPlayer(Core::Player("Tybor", false));
    }
}

QString QtView::askGameToLoad(){
    QDir dir(QApplication::applicationDirPath() + "/saves");
    QStringList saves;
    for(const QString& file : dir.entryList(QStringList() << "*.json")){
        saves << QFileInfo(file).baseName();
    }
    if(saves.isEmpty()){
        return "Nouvelle partie";
    }

    QStringList choices;
    choices << "Nouvelle partie" << saves;
    QInputDialog dialog;
    dialog.setWindowTitle("Codex Naturalis");
    dialog.setLabelText("Nouvelle partie ou reprendre une sauvegarde :");
    dialog.setComboBoxItems(choices);
    dialog.findChild<QComboBox*>()->setMinimumWidth(420);
    QFont bigFont = dialog.font();
    bigFont.setPointSize(12);
    dialog.setFont(bigFont);
    if(dialog.exec() != QDialog::Accepted){
        return "";
    }
    return dialog.textValue();
}

QtView::PlayerSetupDialog::PlayerSetupDialog(QWidget* parent) : QDialog(parent){
    setWindowTitle("Nouvelle partie");
    setMinimumSize(450, 320);
    QFont bigFont = font();
    bigFont.setPointSize(12);
    setFont(bigFont);

    QVBoxLayout* layout = new QVBoxLayout(this);

    QFormLayout* countLayout = new QFormLayout();
    countBox = new QSpinBox();
    countBox->setRange(1, 4);
    countBox->setValue(2);
    countLayout->addRow("Nombre de joueurs :", countBox);
    layout->addLayout(countLayout);

    modeLabel = new QLabel();
    layout->addWidget(modeLabel);

    namesLayout = new QFormLayout();
    layout->addLayout(namesLayout);

    errorLabel = new QLabel();
    errorLabel->setStyleSheet("color: red;");
    layout->addWidget(errorLabel);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    okButton = buttons->button(QDialogButtonBox::Ok);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(countBox, &QSpinBox::valueChanged, this, &PlayerSetupDialog::updateNameFields);

    updateNameFields(countBox->value());
}

void QtView::PlayerSetupDialog::updateNameFields(int count){
    while(static_cast<int>(nameEdits.size()) < count){
        QLineEdit* edit = new QLineEdit();
        connect(edit, &QLineEdit::textChanged, this, &PlayerSetupDialog::validate); //si le texte change validate est appele
        nameEdits.push_back(edit);
        namesLayout->addRow(QString("Joueur %1 :").arg(nameEdits.size()), edit);
    }
    while(static_cast<int>(nameEdits.size()) > count){
        namesLayout->removeRow(namesLayout->rowCount() - 1);
        nameEdits.pop_back();
    }
    if(count == 1){
        modeLabel->setText("Mode solo (vous jouez contre le moine Tybor)");
    }
    else{
        modeLabel->setText(QString("Partie à %1 joueurs.").arg(count));
    }

    validate();
}

void QtView::PlayerSetupDialog::validate(){
    std::vector<std::string> names = getNames();
    std::set<std::string> seen;
    QString error;

    for(const std::string& name : names){
        if(seen.count(name)){
            error = QString("Le nom %1 est utilisé deux fois.").arg(QString::fromStdString(name));
        }
        seen.insert(name);
    }
    if(names.size() == 1 && names[0] == "Tybor"){
        error = "Le nom Tybor est réservé au joueur IA.";
    }

    errorLabel->setText(error);
    okButton->setEnabled(error.isEmpty());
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
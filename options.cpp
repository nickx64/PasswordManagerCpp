//
// Created by Nicolas Liszek on 14/06/2026.
//

#include "options.h"
#include "ui_options.h"
#include "UserManager.h"
#include <QMessageBox>

options::options(UserManager *manager, const User &user, QWidget *parent)
    : QDialog(parent), ui(new Ui::options), userManager(manager), currentUser(user)
{
    ui->setupUi(this);
    ui->stackedWidget->setCurrentWidget(ui->mainPage);

    connect(ui->closeButton, &QPushButton::clicked,
            this, &options::onCloseClicked);
    connect(ui->setupRecoveryQuestion, &QPushButton::clicked,
            this, &options::onSetupRecoveryClicked);
    connect(ui->saveRecoveryButton, &QPushButton::clicked,
            this, &options::onSaveRecoveryClicked);
    connect(ui->recoveryBackButton, &QPushButton::clicked,
            this, &options::onRecoveryBackClicked);
    connect(ui->changePasswordButton, &QPushButton::clicked,
            this, &options::onChangePasswordClicked);
    connect(ui->savePasswordButton, &QPushButton::clicked,
            this, &options::onSavePasswordClicked);
    connect(ui->passwordBackButton, &QPushButton::clicked,
            this, &options::onPasswordBackClicked);

    ui->currentPasswordEdit->setEchoMode(QLineEdit::Password);
    ui->newPasswordEdit->setEchoMode(QLineEdit::Password);

    updateRecoveryStatus();
}

options::~options()
{
    delete ui;
}

void options::onCloseClicked()
{
    reject();
}

void options::updateRecoveryStatus()
{
    const bool recoverySet = userManager->hasRecoverySet(currentUser);

    ui->recoverySetStatus->setText(
        recoverySet
            ? "Pytanie odzyskiwujące: Ustawione"
            : "Pytanie odzyskiwujące: Nieustawione");
    ui->setupRecoveryQuestion->setEnabled(!recoverySet);
}

void options::onSetupRecoveryClicked()
{
    if (userManager->hasRecoverySet(currentUser)) {
        updateRecoveryStatus();
        return;
    }

    ui->recoveryQuestionEdit->clear();
    ui->recoveryAnswerEdit->clear();
    ui->stackedWidget->setCurrentWidget(ui->recoveryPage);
}

void options::onSaveRecoveryClicked()
{
    const QString question = ui->recoveryQuestionEdit->text().trimmed();
    const QString answer = ui->recoveryAnswerEdit->text().trimmed();

    switch (userManager->setupRecovery(currentUser,
                                       question.toStdString(),
                                       answer.toStdString())) {
        case UserManager::SetupRecoveryError::None:
            updateRecoveryStatus();
            ui->stackedWidget->setCurrentWidget(ui->mainPage);
            return;

        case UserManager::SetupRecoveryError::EmptyPrompt:
            QMessageBox::warning(this, "Błąd",
                                 "Pytanie i odpowiedź nie mogą być puste.");
            break;

        case UserManager::SetupRecoveryError::AlreadySetUp:
            QMessageBox::information(this, "Informacja",
                                     "Pytanie odzyskiwujące jest już ustawione.");
            updateRecoveryStatus();
            ui->stackedWidget->setCurrentWidget(ui->mainPage);
            break;

        case UserManager::SetupRecoveryError::InvalidUser:
            QMessageBox::critical(this, "Błąd",
                                  "Nie znaleziono użytkownika.");
            break;

        case UserManager::SetupRecoveryError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

void options::onRecoveryBackClicked()
{
    ui->stackedWidget->setCurrentWidget(ui->mainPage);
}

void options::onChangePasswordClicked()
{
    ui->currentPasswordEdit->clear();
    ui->newPasswordEdit->clear();
    ui->stackedWidget->setCurrentWidget(ui->changePasswordPage);
}

void options::onSavePasswordClicked()
{
    const QString currentPassword = ui->currentPasswordEdit->text();
    const QString newPassword = ui->newPasswordEdit->text();

    switch (userManager->changePassword(currentUser,
                                        currentPassword.toStdString(),
                                        newPassword.toStdString())) {
        case UserManager::ChangePasswordError::None:
            QMessageBox::information(this, "Sukces",
                                     "Hasło zostało zmienione.");
            ui->stackedWidget->setCurrentWidget(ui->mainPage);
            return;

        case UserManager::ChangePasswordError::EmptyPrompt:
            QMessageBox::warning(this, "Błąd",
                                 "Obecne i nowe hasło nie mogą być puste.");
            break;

        case UserManager::ChangePasswordError::InvalidAuthentication:
            QMessageBox::warning(this, "Błąd",
                                 "Niepoprawne obecne hasło.");
            break;

        case UserManager::ChangePasswordError::InvalidUser:
            QMessageBox::critical(this, "Błąd",
                                  "Nie znaleziono użytkownika.");
            break;

        case UserManager::ChangePasswordError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

void options::onPasswordBackClicked()
{
    ui->stackedWidget->setCurrentWidget(ui->mainPage);
}

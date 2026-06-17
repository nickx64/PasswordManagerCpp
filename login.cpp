//
// Created by Nicolas Liszek on 14/05/2026.
//
#include "login.h"
#include "ui_login.h"
#include "UserManager.h"
#include <QMessageBox>

login::login(UserManager *manager, QWidget *parent)
    : QDialog(parent), ui(new Ui::login), userManager(manager)
{
    ui->setupUi(this);
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    ui->passwordEdit->setEchoMode(QLineEdit::Password);
    ui->newPasswordEdit->setEchoMode(QLineEdit::Password);

    connect(ui->loginButton, &QPushButton::clicked,
            this, &login::onLoginClicked);
    connect(ui->forgotButton, &QPushButton::clicked,
            this, &login::onForgotClicked);
    connect(ui->saveForgotButton, &QPushButton::clicked,
            this, &login::onSaveForgotClicked);
    connect(ui->forgotBackButton, &QPushButton::clicked,
            this, &login::onForgotBackClicked);
}

login::~login()
{
    delete ui;
}

void login::onLoginClicked()
{
    const QString username = ui->usernameEdit->text().trimmed();
    const QString password = ui->passwordEdit->text();

    std::optional<User> user;

    switch (userManager->loginUser(username.toStdString(),
                                   password.toStdString(),
                                   user)) {
        case UserManager::LoginError::None:
            loggedInUser = std::move(user);
            accept();
            return;

        case UserManager::LoginError::EmptyCredentials:
            QMessageBox::warning(this, "Błąd",
                                 "Nazwa użytkownika i hasło nie mogą być puste.");
            break;

        case UserManager::LoginError::UserNotFound:
            QMessageBox::warning(this, "Błąd",
                                 "Nie znaleziono użytkownika.");
            break;

        case UserManager::LoginError::WrongPassword:
            QMessageBox::warning(this, "Błąd",
                                 "Niepoprawne hasło.");
            break;

        case UserManager::LoginError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

void login::onForgotClicked()
{
    const QString username = ui->usernameEdit->text().trimmed();

    if (username.isEmpty()) {
        QMessageBox::warning(this, "Błąd",
                             "Wpisz nazwę użytkownika, aby odzyskać hasło.");
        return;
    }

    std::string question;
    switch (userManager->getRecoveryQuestion(username.toStdString(), question)) {
        case UserManager::RecoveryQuestionError::None:
            forgotUsername = username.toStdString();
            ui->recoveryQuestionDisplay->setText(
                QString::fromStdString(question));
            ui->recoveryAnswerEdit->clear();
            ui->newPasswordEdit->clear();
            ui->stackedWidget->setCurrentWidget(ui->forgotPage);
            return;

        case UserManager::RecoveryQuestionError::InvalidUser:
            QMessageBox::warning(this, "Błąd",
                                 "Nie znaleziono użytkownika.");
            break;

        case UserManager::RecoveryQuestionError::NoRecoverySet:
            QMessageBox::information(this, "Informacja",
                                     "Ten użytkownik nie ustawił pytania odzyskiwującego.");
            break;

        case UserManager::RecoveryQuestionError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

void login::onSaveForgotClicked()
{
    const QString answer = ui->recoveryAnswerEdit->text().trimmed();
    const QString newPassword = ui->newPasswordEdit->text();

    switch (userManager->forgotPassword(forgotUsername,
                                        answer.toStdString(),
                                        newPassword.toStdString())) {
        case UserManager::ForgotPasswordError::None:
            QMessageBox::information(this, "Sukces",
                                     "Hasło zostało zmienione. Możesz się teraz zalogować.");
            ui->passwordEdit->clear();
            ui->stackedWidget->setCurrentWidget(ui->loginPage);
            return;

        case UserManager::ForgotPasswordError::EmptyPrompt:
            QMessageBox::warning(this, "Błąd",
                                 "Odpowiedź i nowe hasło nie mogą być puste.");
            break;

        case UserManager::ForgotPasswordError::IncorrectAnswer:
            QMessageBox::warning(this, "Błąd",
                                 "Niepoprawna odpowiedź na pytanie odzyskiwujące.");
            break;

        case UserManager::ForgotPasswordError::NoRecoverySet:
            QMessageBox::information(this, "Informacja",
                                     "Ten użytkownik nie ustawił pytania odzyskiwującego.");
            ui->stackedWidget->setCurrentWidget(ui->loginPage);
            break;

        case UserManager::ForgotPasswordError::InvalidUser:
            QMessageBox::critical(this, "Błąd",
                                  "Nie znaleziono użytkownika.");
            ui->stackedWidget->setCurrentWidget(ui->loginPage);
            break;

        case UserManager::ForgotPasswordError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

void login::onForgotBackClicked()
{
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
}

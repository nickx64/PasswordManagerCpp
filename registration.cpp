//
// Created by Nicolas Liszek on 12/05/2026.
//
#include "registration.h"
#include "ui_registration.h"
#include "UserManager.h"
#include "User.h"
#include <QMessageBox>

registration::registration(UserManager *manager, QWidget *parent)
    : QDialog(parent), ui(new Ui::registration), userManager(manager)
{
    ui->setupUi(this);
    ui->passwordEdit->setEchoMode(QLineEdit::Password);

    connect(ui->registerButton, &QPushButton::clicked,
            this, &registration::onRegisterClicked);
}

registration::~registration()
{
    delete ui;
}

void registration::onRegisterClicked()
{
    const QString username = ui->usernameEdit->text().trimmed();
    const QString password = ui->passwordEdit->text();

    User newUser(username.toStdString(), password.toStdString());

    switch (userManager->registerUser(newUser)) {
        case UserManager::RegisterError::None:
            createdUser = std::move(newUser);
            accept();
            return;

        case UserManager::RegisterError::EmptyCredentials:
            QMessageBox::warning(this, "Błąd",
                                 "Nazwa użytkownika i hasło nie mogą być puste.");
            break;

        case UserManager::RegisterError::UserAlreadyExists:
            QMessageBox::warning(this, "Błąd",
                                 "Użytkownik o tej nazwie już istnieje.");
            break;

        case UserManager::RegisterError::DatabaseError:
            QMessageBox::critical(this, "Błąd",
                                  "Błąd bazy danych. Spróbuj ponownie później.");
            break;
    }
}

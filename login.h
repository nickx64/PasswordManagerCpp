//
// Created by Nicolas Liszek on 14/05/2026.
//

#ifndef PASSWORDMANAGER_LOGIN_H
#define PASSWORDMANAGER_LOGIN_H

#include <QDialog>
#include <optional>
#include <string>
#include "User.h"

class UserManager;

QT_BEGIN_NAMESPACE
namespace Ui {
    class login;
}
QT_END_NAMESPACE

class login : public QDialog {
    Q_OBJECT

public:
    explicit login(UserManager *manager, QWidget *parent = nullptr);
    ~login() override;

    std::optional<User> authenticatedUser() const { return loggedInUser; }

private slots:
    void onLoginClicked();
    void onForgotClicked();
    void onSaveForgotClicked();
    void onForgotBackClicked();

private:
    Ui::login *ui;
    UserManager *userManager;
    std::optional<User> loggedInUser;
    std::string forgotUsername;
};

#endif //PASSWORDMANAGER_LOGIN_H

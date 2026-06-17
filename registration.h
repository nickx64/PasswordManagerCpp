//
// Created by Nicolas Liszek on 12/05/2026.
//

#ifndef PASSWORDMANAGER_REGISTRATION_H
#define PASSWORDMANAGER_REGISTRATION_H

#include <QDialog>
#include <optional>
#include "User.h"

class UserManager;

QT_BEGIN_NAMESPACE
namespace Ui {
    class registration;
}
QT_END_NAMESPACE

class registration : public QDialog {
    Q_OBJECT

public:
    explicit registration(UserManager *manager,QWidget *parent = nullptr);
    ~registration() override;

    std::optional<User> registeredUser() const { return createdUser; }

private slots:
    void onRegisterClicked();

private:
    Ui::registration *ui;
    UserManager *userManager;
    std::optional<User> createdUser;
};


#endif //PASSWORDMANAGER_REGISTRATION_H
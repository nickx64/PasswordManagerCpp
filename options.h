//
// Created by Nicolas Liszek on 14/06/2026.
//

#ifndef PASSWORDMANAGER_OPTIONS_H
#define PASSWORDMANAGER_OPTIONS_H

#include <QDialog>
#include "User.h"

class UserManager;

QT_BEGIN_NAMESPACE
namespace Ui {
    class options;
}
QT_END_NAMESPACE

class options : public QDialog {
    Q_OBJECT

public:
    explicit options(UserManager *manager, const User &user, QWidget *parent = nullptr);
    ~options() override;

private slots:
    void onCloseClicked();
    void onSetupRecoveryClicked();
    void onSaveRecoveryClicked();
    void onRecoveryBackClicked();
    void onChangePasswordClicked();
    void onSavePasswordClicked();
    void onPasswordBackClicked();

private:
    void updateRecoveryStatus();

    Ui::options *ui;
    UserManager *userManager;
    User currentUser;
};

#endif //PASSWORDMANAGER_OPTIONS_H

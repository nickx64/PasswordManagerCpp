//
// Created by Nicolas Liszek on 12/05/2026.
//

#ifndef PASSWORDMANAGER_MAINWINDOW_H
#define PASSWORDMANAGER_MAINWINDOW_H


#include <QMainWindow>
#include <QPushButton>
#include <optional>
#include "User.h"
#include "UserManager.h"



QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onRegisterClicked();
    void onLoginClicked();
    void onOptionsClicked();
    void onLogoutClicked();
    void onExitClicked();

private:
    void showWelcomeScreen(const User& user);
    void refreshUserList();

    Ui::MainWindow *ui;
    UserManager userManager;
    std::optional<User> currentUser;
};


#endif //PASSWORDMANAGER_MAINWINDOW_H
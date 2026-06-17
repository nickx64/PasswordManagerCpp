//
// Created by Nicolas Liszek on 12/05/2026.
//

#include "mainWindow.h"
#include "ui_mainWindow.h"
#include "User.h"
#include "registration.h"
#include "login.h"
#include "options.h"
#include "UserManager.h"
#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->centralwidget->setCurrentWidget(ui->page);
    ui->welcomePageLayout->setStretch(0, 2);
    ui->welcomePageLayout->setStretch(1, 3);
    ui->welcomeRightLayout->setStretch(1, 1);
    connect(ui->createAccountButton, &QPushButton::clicked, this, &MainWindow::onRegisterClicked);
    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::onLoginClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::onExitClicked);
    connect(ui->optionsButton, &QPushButton::clicked, this, &MainWindow::onOptionsClicked);
    connect(ui->logoutButton, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onRegisterClicked()
{
    registration dialog(&userManager, this);
    if (dialog.exec() == QDialog::Accepted) {
        if (const auto user = dialog.registeredUser()) {
            showWelcomeScreen(*user);
        }
    }
}

void MainWindow::onLoginClicked()
{
    login dialog(&userManager, this);
    if (dialog.exec() == QDialog::Accepted) {
        if (const auto user = dialog.authenticatedUser()) {
            showWelcomeScreen(*user);
        }
    }
}

void MainWindow::showWelcomeScreen(const User& user)
{
    currentUser = user;
    ui->welcomeLabel->setText(
        QString("Witaj, %1").arg(QString::fromStdString(user.get_username())));
    ui->centralwidget->setCurrentWidget(ui->welcomePage);
    refreshUserList();
}

void MainWindow::onOptionsClicked()
{
    if (!currentUser) {
        return;
    }

    options dialog(&userManager, *currentUser, this);
    dialog.exec();
}

void MainWindow::onLogoutClicked()
{
    currentUser.reset();
    ui->centralwidget->setCurrentWidget(ui->page);
}

void MainWindow::onExitClicked()
{
    QApplication::quit();
}

void MainWindow::refreshUserList()
{
    if (!currentUser) {
        return;
    }

    QWidget *container = ui->scrollAreaWidgetContents;

    if (QLayout *oldLayout = container->layout()) {
        while (QLayoutItem *item = oldLayout->takeAt(0)) {
            if (QWidget *widget = item->widget()) {
                widget->deleteLater();
            }
            delete item;
        }
        delete oldLayout;
    }

    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);
    layout->setAlignment(Qt::AlignTop);

    std::vector<std::pair<std::string, std::string>> users;
    userManager.listAllUsers(*currentUser, users);

    if (users.empty()) {
        auto *emptyLabel = new QLabel("Brak użytkowników do wyświetlenia.", container);
        layout->addWidget(emptyLabel);
        return;
    }

    for (const auto &[username, role] : users) {
        auto *userLabel = new QLabel(
            QString("%1 - %2")
                .arg(QString::fromStdString(username))
                .arg(QString::fromStdString(role)),
            container);
        layout->addWidget(userLabel);
    }
}
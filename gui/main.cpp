
#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFont>
#include <QMessageBox>

#include "bookstore_adapter.hpp"
#include "dialogs/login_dialog.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setFont(QFont("Noto Sans CJK SC", 11));

    app.setQuitOnLastWindowClosed(false);

    app.setStyleSheet(R"(
        QDialog {
            background-color: #F5F5EF;
        }

        QLabel {
            color: #34483F;
        }

        QLabel#title {
            color: #214E3F;
            font-size: 32px;
            font-weight: bold;
        }

        QLabel#subtitle {
            color: #75867C;
            font-size: 16px;
        }

        QLabel#footer {
            color: #91A096;
            font-size: 11px;
        }

        QLineEdit {
            background-color: white;
            color: #263D33;
            border: 1px solid #C9D2CA;
            border-radius: 6px;
            padding: 8px 10px;
            min-height: 22px;
        }

        QLineEdit:focus {
            border: 1px solid #347D64;
        }

        QPushButton {
            background-color: #286B53;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 10px 18px;
            font-size: 15px;
            font-weight: bold;
            min-height: 20px;
        }

        QPushButton:hover {
            background-color: #35866A;
        }

        QPushButton:pressed {
            background-color: #1D503E;
        }

        QPushButton#secondaryButton {
            background-color: transparent;
            color: #286B53;
            border: 1px solid #A8BDB0;
        }

        QPushButton#secondaryButton:hover {
            background-color: #E2EDE5;
        }

        QCheckBox {
            color: #64786B;
        }
    )");

    BookstoreAdapter adapter;

    while (true) {
        LoginDialog loginDialog(adapter);

        if (loginDialog.exec() != QDialog::Accepted) {
            break;
        }

        // 临时主窗口，下一阶段正式替换
        QDialog mainWindow;
        mainWindow.setWindowTitle("Bookstore - 管理系统");
        mainWindow.resize(800, 550);

        auto *layout = new QVBoxLayout(&mainWindow);
        layout->setContentsMargins(40, 30, 40, 30);

        auto *title = new QLabel("Bookstore");
        title->setObjectName("title");
        title->setAlignment(Qt::AlignCenter);

        auto *welcome = new QLabel(
            "欢迎进入书店管理系统，" +
            loginDialog.userID()
        );

        welcome->setAlignment(Qt::AlignCenter);

        auto *logoutButton = new QPushButton("退出登录");

        layout->addStretch();
        layout->addWidget(title);
        layout->addWidget(welcome);
        layout->addStretch();

        layout->addWidget(
            logoutButton, 0, Qt::AlignHCenter
        );

        QObject::connect(
            logoutButton,
            &QPushButton::clicked,
            &mainWindow,
            &QDialog::accept
        );

        int result = mainWindow.exec();

        CommandResult logoutResult = adapter.logout();

        if (!logoutResult.success) {
            QMessageBox::warning(
                nullptr,
                "系统错误",
                "退出登录失败，程序将关闭"
            );
            break;
        }

        if (result != QDialog::Accepted) {
            break;
        }
    }

    return 0;
}
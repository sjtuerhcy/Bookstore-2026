
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QFont>
#include <QEventLoop>
#include <QMessageBox>
#include <QString>

#include "bookstore_adapter.hpp"
#include "dialogs/login_dialog.hpp"
#include "mainwindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("Bookstore");
    app.setApplicationVersion("1.0.0");

    app.setFont(QFont("Noto Sans CJK SC", 11));

    app.setQuitOnLastWindowClosed(false);

    // 加载统一的 QSS 样式
    QFile styleFile(":/styles/style.qss");

    if (styleFile.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(
            QString::fromUtf8(styleFile.readAll())
        );
        styleFile.close();
    }

    // 整个程序共用一个后端实例
    BookstoreAdapter adapter;

    while (true) {
        LoginDialog loginDialog(adapter);

        if (loginDialog.exec() != QDialog::Accepted) {
            break;
        }

        MainWindow mainWindow(
            adapter,
            loginDialog.userID()
        );

        QEventLoop sessionLoop;

        QObject::connect(
            &mainWindow,
            &MainWindow::sessionEnded,
            &sessionLoop,
            &QEventLoop::quit
        );

        mainWindow.show();

        sessionLoop.exec();

        // 主窗口关闭后，清理剩余登录状态
        bool cleanupSuccess = true;

        while (adapter.sessionDepth() > 0) {
            CommandResult result = adapter.logout();

            if (!result.success) {
                cleanupSuccess = false;
                break;
            }
        }

        if (!cleanupSuccess) {
            QMessageBox::warning(
                nullptr,
                "系统错误",
                "退出登录失败，程序将关闭"
            );
            break;
        }

        // 如果是退出登录，则重新打开登录窗口
        // 如果是关闭主窗口，则结束程序
        if (!mainWindow.logoutRequested()) {
            break;
        }
    }

    return 0;
}
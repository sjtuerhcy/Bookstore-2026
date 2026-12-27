#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QFont>
#include <QEventLoop>
#include <QMessageBox>
#include <QLockFile>
#include <QDir>
#include <QStyleFactory>
#include "bookstore_adapter.hpp"
#include "dialogs/login_dialog.hpp"
#include "mainwindow.hpp"

int main(int argc,char *argv[]) {
    QApplication app(argc,argv);
    app.setApplicationName("Bookstore");
    app.setApplicationVersion("1.0.0");
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setFont(QFont("Noto Sans CJK SC",11));
    app.setQuitOnLastWindowClosed(false);

    QFile style(":/styles/style.qss");
    if(style.open(QIODevice::ReadOnly)) app.setStyleSheet(QString::fromUtf8(style.readAll()));

    // Prevent two GUI instances from writing to the same working directory.
    // The unchanged CLI does not participate in this lock: do not run it concurrently.
    QLockFile lock(QDir::current().filePath(".bookstore-gui.lock"));
    if(!lock.tryLock(0)) {
        QMessageBox::warning(nullptr,"无法启动","当前数据目录已有 GUI 实例运行。");
        return 1;
    }
    BookstoreAdapter adapter;
    while(true) {
        LoginDialog login(adapter);
        if(login.exec()!=QDialog::Accepted) break;
        MainWindow window(adapter,login.userID());
        QEventLoop loop;
        QObject::connect(&window,&MainWindow::sessionEnded,&loop,&QEventLoop::quit);
        window.show();
        loop.exec();

        bool ok=true;
        while(adapter.sessionDepth()>0) {
            if(!adapter.logout().success) {ok=false;break;}
        }
        if(!ok) {
            QMessageBox::warning(nullptr,"系统错误","退出会话失败，程序将关闭。");
            break;
        }
        if(!window.logoutRequested()) break;
    }
    adapter.execute("quit");
    return 0;
}

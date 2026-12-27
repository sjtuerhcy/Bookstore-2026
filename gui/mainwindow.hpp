
#pragma once

#include <QMainWindow>
#include <QString>
#include <QVector>

class BookstoreAdapter;
class QStackedWidget;
class QPushButton;
class QCloseEvent;
class QWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(
        BookstoreAdapter &adapter,
        const QString &userID,
        QWidget *parent = nullptr
    );

    bool logoutRequested() const;

signals:
    void sessionEnded();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    BookstoreAdapter &adapter_;

    QString userID_;

    bool logoutRequested_ = false;

    QStackedWidget *pages_;

    QVector<QPushButton *> navButtons_;

    void setupUi();
    void switchPage(int index);
    void requestLogout();

    QWidget *createDashboard();

    QWidget *createPlaceholder(
        const QString &title,
        const QString &description
    );
};

#pragma once

#include <QMainWindow>
#include <QString>
#include <QVector>

class BookstoreAdapter;
class QStackedWidget;
class QPushButton;
class QCloseEvent;
class QWidget;
class QLabel;
class BookPage;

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

    int privilege_ = 0;

    bool logoutRequested_ = false;

    QStackedWidget *pages_;

    QVector<QPushButton *> navButtons_;

    QLabel *userLabel_;
    QLabel *sessionLabel_;
    
    BookPage *bookQueryPage_;
    BookPage *bookPurchasePage_;

    void setupUi();

    void switchPage(int index);

    void requestLogout();

    void switchAccount();

    void refreshSession();

    void applyPermissions();

    bool canAccessPage(int index) const;

    QString privilegeText() const;

    void rebuildDashboard();

    QWidget *createDashboard();

    QWidget *createPlaceholder(
        const QString &title,
        const QString &description
    );
};
#pragma once
#include <QMainWindow>
#include <QString>
#include <QVector>

class BookstoreAdapter;
class QStackedWidget;
class QPushButton;
class QLabel;
class QCloseEvent;
class BookPage;
class ReportPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(BookstoreAdapter &adapter,const QString &userID,QWidget *parent=nullptr);
    bool logoutRequested() const;
signals:
    void sessionEnded();
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    BookstoreAdapter &adapter_;
    QString userID_;
    int privilege_=0;
    bool logoutRequested_=false;
    QStackedWidget *pages_=nullptr;
    QVector<QPushButton*> navButtons_;
    QLabel *userLabel_=nullptr;
    QLabel *sessionLabel_=nullptr;
    QVector<BookPage*> bookPages_;
    ReportPage *financePage_=nullptr;
    ReportPage *logPage_=nullptr;
    void setupUi();
    void refreshSession();
    void rebuildPages();
    void switchPage(int index);
    void requestLogout();
    void switchAccount();
    bool canAccessPage(int index) const;
    QString privilegeText() const;
    QWidget *createDashboard();
};

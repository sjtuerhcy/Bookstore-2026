#pragma once
#include <QWidget>

class BookstoreAdapter;
class QLabel;
class QPlainTextEdit;
class QLineEdit;
class QPushButton;

class AccountPage : public QWidget {
public:
    explicit AccountPage(BookstoreAdapter &adapter, QWidget *parent = nullptr);
private:
    BookstoreAdapter &adapter_;
    void change(bool reset);
    void add();
    void remove();
};

class ReportPage : public QWidget {
public:
    explicit ReportPage(BookstoreAdapter &adapter, bool finance, QWidget *parent = nullptr);
    void refresh();
private:
    BookstoreAdapter &adapter_;
    bool finance_;
    QLineEdit *count_ = nullptr;
    QPlainTextEdit *output_;
    QLabel *status_;
    void showResult(int type);
    void exportText();
};

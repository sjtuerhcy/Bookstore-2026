
#pragma once

#include <string>
#include <QWidget>
#include <QString>

class BookstoreAdapter;
class QComboBox;
class QLineEdit;
class QTableWidget;
class QPushButton;
class QLabel;

class BookPage : public QWidget {
public:
    explicit BookPage(
        BookstoreAdapter &adapter,
        bool purchaseMode = false,
        QWidget *parent = nullptr
    );

    void refresh();

private:
    BookstoreAdapter &adapter_;

    bool purchaseMode_;

    QComboBox *filterBox_;
    QLineEdit *searchEdit_;
    QTableWidget *table_;
    QPushButton *buyButton_;
    QLabel *statusLabel_;

    void search();

    void displayBooks(const std::string &output);

    void buySelectedBook();

    void updateSelection();
};

#pragma once

#include <QDialog>

class BookstoreAdapter;
class QLineEdit;
class QLabel;

class SwitchUserDialog : public QDialog {
public:
    explicit SwitchUserDialog(
        BookstoreAdapter &adapter,
        QWidget *parent = nullptr
    );

private:
    BookstoreAdapter &adapter_;

    QLineEdit *userIdEdit_;
    QLineEdit *passwordEdit_;
    QLabel *statusLabel_;

    void switchAccount();
};
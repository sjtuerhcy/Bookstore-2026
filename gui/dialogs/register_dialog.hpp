
#pragma once

#include <QDialog>

class BookstoreAdapter;
class QLineEdit;

class RegisterDialog : public QDialog {
public:
    explicit RegisterDialog(
        BookstoreAdapter &adapter,
        QWidget *parent = nullptr
    );

private:
    BookstoreAdapter &adapter_;

    QLineEdit *userIdEdit_;
    QLineEdit *usernameEdit_;
    QLineEdit *passwordEdit_;
    QLineEdit *confirmEdit_;

    void registerAccount();
};
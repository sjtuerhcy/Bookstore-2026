
#pragma once

#include <QDialog>
#include <QString>

class BookstoreAdapter;
class QLineEdit;
class QLabel;

class LoginDialog : public QDialog {
public:
    explicit LoginDialog(
        BookstoreAdapter &adapter,
        QWidget *parent = nullptr
    );

    QString userID() const;

private:
    BookstoreAdapter &adapter_;

    QLineEdit *userIdEdit_;
    QLineEdit *passwordEdit_;
    QLabel *statusLabel_;

    QString currentUser_;

    void login();
    void openRegisterDialog();
};
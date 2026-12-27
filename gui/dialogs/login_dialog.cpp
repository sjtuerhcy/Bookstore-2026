
#include "login_dialog.hpp"
#include "register_dialog.hpp"
#include "../bookstore_adapter.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QFormLayout>

LoginDialog::LoginDialog(
    BookstoreAdapter &adapter,
    QWidget *parent
)
    : QDialog(parent), adapter_(adapter) {

    setWindowTitle("Bookstore - 用户登录");
    setFixedSize(480, 440);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(45, 30, 45, 30);
    layout->setSpacing(16);

    auto *title = new QLabel("Bookstore");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);

    auto *subtitle = new QLabel("书店管理系统");
    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);

    userIdEdit_ = new QLineEdit;
    passwordEdit_ = new QLineEdit;

    userIdEdit_->setPlaceholderText("请输入用户 ID");
    passwordEdit_->setPlaceholderText("请输入密码");
    passwordEdit_->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->setSpacing(14);

    form->addRow("用户 ID", userIdEdit_);
    form->addRow("密码", passwordEdit_);

    auto *showPassword = new QCheckBox("显示密码");

    auto *loginButton = new QPushButton("登 录");
    auto *registerButton = new QPushButton("注册新账户");

    registerButton->setObjectName("secondaryButton");

    statusLabel_ = new QLabel("请输入账户信息");
    statusLabel_->setAlignment(Qt::AlignCenter);

    auto *footer = new QLabel("BOOKSTORE · 2026");
    footer->setObjectName("footer");
    footer->setAlignment(Qt::AlignCenter);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addStretch();
    layout->addLayout(form);
    layout->addWidget(showPassword);
    layout->addWidget(loginButton);
    layout->addWidget(registerButton);
    layout->addWidget(statusLabel_);
    layout->addStretch();
    layout->addWidget(footer);

    connect(
        showPassword,
        &QCheckBox::toggled,
        this,
        [this](bool checked) {
            passwordEdit_->setEchoMode(
                checked
                    ? QLineEdit::Normal
                    : QLineEdit::Password
            );
        }
    );

    connect(
        loginButton,
        &QPushButton::clicked,
        this,
        &LoginDialog::login
    );

    connect(
        registerButton,
        &QPushButton::clicked,
        this,
        &LoginDialog::openRegisterDialog
    );

    connect(
        passwordEdit_,
        &QLineEdit::returnPressed,
        this,
        &LoginDialog::login
    );

    userIdEdit_->setFocus();
}

void LoginDialog::login() {
    QString userID = userIdEdit_->text();
    QString password = passwordEdit_->text();

    if (userID.isEmpty() || password.isEmpty()) {
        statusLabel_->setText("请输入用户 ID 和密码");
        statusLabel_->setStyleSheet("color: #C0392B;");
        return;
    }

    CommandResult result = adapter_.login(
        userID.toStdString(),
        password.toStdString()
    );

    passwordEdit_->clear();

    if (!result.success) {
        statusLabel_->setText("用户 ID 或密码错误");
        statusLabel_->setStyleSheet("color: #C0392B;");
        passwordEdit_->setFocus();
        return;
    }

    currentUser_ = userID;

    accept();
}

void LoginDialog::openRegisterDialog() {
    RegisterDialog dialog(adapter_, this);

    if (dialog.exec() == QDialog::Accepted) {
        statusLabel_->setText("注册成功，请登录");
        statusLabel_->setStyleSheet("color: #286B53;");
    }
}

QString LoginDialog::userID() const {
    return currentUser_;
}
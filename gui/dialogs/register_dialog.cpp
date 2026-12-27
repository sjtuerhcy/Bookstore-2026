
#include "register_dialog.hpp"
#include "../bookstore_adapter.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>

RegisterDialog::RegisterDialog(
    BookstoreAdapter &adapter,
    QWidget *parent
)
    : QDialog(parent), adapter_(adapter) {

    setWindowTitle("Bookstore - 注册账户");
    setFixedSize(440, 390);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 25, 30, 25);
    layout->setSpacing(18);

    auto *title = new QLabel("创建账户");
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("title");

    userIdEdit_ = new QLineEdit;
    usernameEdit_ = new QLineEdit;
    passwordEdit_ = new QLineEdit;
    confirmEdit_ = new QLineEdit;

    userIdEdit_->setPlaceholderText("请输入用户 ID");
    usernameEdit_->setPlaceholderText("请输入用户名");
    passwordEdit_->setPlaceholderText("请输入密码");
    confirmEdit_->setPlaceholderText("再次输入密码");

    passwordEdit_->setEchoMode(QLineEdit::Password);
    confirmEdit_->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->setSpacing(12);

    form->addRow("用户 ID", userIdEdit_);
    form->addRow("用户名", usernameEdit_);
    form->addRow("密码", passwordEdit_);
    form->addRow("确认密码", confirmEdit_);

    auto *registerButton = new QPushButton("注册");
    auto *cancelButton = new QPushButton("取消");

    cancelButton->setObjectName("secondaryButton");

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(cancelButton);
    buttons->addWidget(registerButton);

    layout->addWidget(title);
    layout->addLayout(form);
    layout->addStretch();
    layout->addLayout(buttons);

    connect(
        registerButton,
        &QPushButton::clicked,
        this,
        &RegisterDialog::registerAccount
    );

    connect(
        cancelButton,
        &QPushButton::clicked,
        this,
        &QDialog::reject
    );

    connect(
        confirmEdit_,
        &QLineEdit::returnPressed,
        this,
        &RegisterDialog::registerAccount
    );
}

void RegisterDialog::registerAccount() {
    QString userID = userIdEdit_->text();
    QString username = usernameEdit_->text();
    QString password = passwordEdit_->text();
    QString confirm = confirmEdit_->text();

    if (userID.isEmpty() ||
        username.isEmpty() ||
        password.isEmpty() ||
        confirm.isEmpty()) {

        QMessageBox::warning(
            this, "注册失败", "请填写所有信息"
        );
        return;
    }

    if (password != confirm) {
        QMessageBox::warning(
            this, "注册失败", "两次输入的密码不一致"
        );
        return;
    }

    CommandResult result = adapter_.registerUser(
        userID.toStdString(),
        password.toStdString(),
        username.toStdString()
    );

    if (!result.success) {
        QMessageBox::warning(
            this,
            "注册失败",
            "用户 ID 已存在或账户信息不符合要求"
        );
        return;
    }

    QMessageBox::information(
        this,
        "注册成功",
        "账户创建成功，请返回登录"
    );

    accept();
}
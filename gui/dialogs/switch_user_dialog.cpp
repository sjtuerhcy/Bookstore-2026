
#include "switch_user_dialog.hpp"
#include "../bookstore_adapter.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>

SwitchUserDialog::SwitchUserDialog(
    BookstoreAdapter &adapter,
    QWidget *parent
)
    : QDialog(parent), adapter_(adapter) {

    setWindowTitle("切换账户");
    setMinimumWidth(460);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 25, 30, 25);
    layout->setSpacing(16);

    auto *title = new QLabel("切换账户");
    title->setObjectName("pageTitle");

    auto *hint = new QLabel(
        "输入目标账户及密码。"
        "如果当前账户权限高于目标账户，"
        "可以尝试留空密码进行切换。"
    );

    hint->setWordWrap(true);
    hint->setObjectName("pageSubtitle");

    userIdEdit_ = new QLineEdit;
    passwordEdit_ = new QLineEdit;

    userIdEdit_->setPlaceholderText("目标用户 ID");
    passwordEdit_->setPlaceholderText("目标账户密码");

    passwordEdit_->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;

    form->addRow("用户 ID", userIdEdit_);
    form->addRow("密码", passwordEdit_);

    statusLabel_ = new QLabel;
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet("color: #C0392B;");

    auto *cancelButton = new QPushButton("取消");
    cancelButton->setObjectName("secondaryButton");

    auto *confirmButton = new QPushButton("确认切换");

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(confirmButton);

    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addLayout(form);
    layout->addWidget(statusLabel_);
    layout->addLayout(buttons);

    connect(
        cancelButton,
        &QPushButton::clicked,
        this,
        &QDialog::reject
    );

    connect(
        confirmButton,
        &QPushButton::clicked,
        this,
        &SwitchUserDialog::switchAccount
    );

    connect(
        passwordEdit_,
        &QLineEdit::returnPressed,
        this,
        &SwitchUserDialog::switchAccount
    );
}

void SwitchUserDialog::switchAccount() {
    if (userIdEdit_->text().isEmpty()) {
        statusLabel_->setText("请输入目标用户 ID");
        return;
    }

    CommandResult result = adapter_.switchUser(
        userIdEdit_->text().toStdString(),
        passwordEdit_->text().toStdString()
    );

    passwordEdit_->clear();

    if (!result.success) {
        statusLabel_->setText(
            "切换失败：账户不存在、密码错误或权限不足。"
        );
        return;
    }

    accept();
}
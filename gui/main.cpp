
#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QCheckBox>
#include <QFont>

#include "bookstore_adapter.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setFont(QFont("Noto Sans CJK SC", 11));

    // 1. 创建真实后端适配器
    BookstoreAdapter adapter;

    // 2. 创建登录窗口
    QWidget window;
    window.setObjectName("loginWindow");
    window.setWindowTitle("Bookstore - 用户登录");
    window.setFixedSize(480, 420);

    // 3. 创建整体布局
    auto *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(45, 30, 45, 30);
    layout->setSpacing(16);

    // 4. 创建标题
    auto *title = new QLabel("Bookstore");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);

    auto *subtitle = new QLabel("书店管理系统");
    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);

    // 5. 创建输入框
    auto *usernameEdit = new QLineEdit;
    auto *passwordEdit = new QLineEdit;

    usernameEdit->setPlaceholderText("请输入用户 ID");
    passwordEdit->setPlaceholderText("请输入密码");

    passwordEdit->setEchoMode(QLineEdit::Password);

    usernameEdit->setMinimumHeight(38);
    passwordEdit->setMinimumHeight(38);

    auto *form = new QFormLayout;
    form->setSpacing(14);

    form->addRow("用户 ID", usernameEdit);
    form->addRow("密码", passwordEdit);

    // 6. 显示密码复选框
    auto *showPassword = new QCheckBox("显示密码");

    // 7. 登录按钮
    auto *loginButton = new QPushButton("登 录");
    loginButton->setMinimumHeight(44);

    // 8. 状态提示
    auto *statusLabel = new QLabel("请输入账户信息");
    statusLabel->setObjectName("statusLabel");
    statusLabel->setAlignment(Qt::AlignCenter);

    auto *footer = new QLabel("BOOKSTORE · 2026");
    footer->setObjectName("footer");
    footer->setAlignment(Qt::AlignCenter);

    // 9. 将所有控件加入布局
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addStretch();
    layout->addLayout(form);
    layout->addWidget(showPassword);
    layout->addWidget(loginButton);
    layout->addWidget(statusLabel);
    layout->addStretch();
    layout->addWidget(footer);

    // 10. QSS 界面样式
    window.setStyleSheet(R"(
        QWidget#loginWindow {
            background-color: #F5F5EF;
        }

        QLabel {
            color: #34483F;
        }

        QLabel#title {
            color: #214E3F;
            font-size: 34px;
            font-weight: bold;
        }

        QLabel#subtitle {
            color: #75867C;
            font-size: 16px;
        }

        QLabel#statusLabel {
            color: #75867C;
            font-size: 13px;
        }

        QLabel#footer {
            color: #91A096;
            font-size: 11px;
        }

        QLineEdit {
            background-color: white;
            color: #263D33;
            border: 1px solid #C9D2CA;
            border-radius: 6px;
            padding: 5px 10px;
        }

        QLineEdit:focus {
            border: 1px solid #347D64;
        }

        QPushButton {
            background-color: #286B53;
            color: white;
            border: none;
            border-radius: 6px;
            font-size: 16px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #35866A;
        }

        QPushButton:pressed {
            background-color: #1D503E;
        }

        QCheckBox {
            color: #64786B;
        }
    )");

    // 11. 显示或隐藏密码
    QObject::connect(
        showPassword,
        &QCheckBox::toggled,
        &window,
        [passwordEdit](bool checked) {
            passwordEdit->setEchoMode(
                checked
                    ? QLineEdit::Normal
                    : QLineEdit::Password
            );
        }
    );

    // 12. 登录按钮连接真实 Bookstore 后端
    QObject::connect(
        loginButton,
        &QPushButton::clicked,
        &window,
        [&]() {
            std::string userID =
                usernameEdit->text().toStdString();

            std::string password =
                passwordEdit->text().toStdString();

            // 调用上一阶段编写的适配器
            CommandResult result =
                adapter.login(userID, password);

            passwordEdit->clear();

            if (result.success) {
                statusLabel->setText(
                    "登录成功：" +
                    QString::fromStdString(userID)
                );

                statusLabel->setStyleSheet(
                    "color: #286B53;"
                );

                QMessageBox::information(
                    &window,
                    "登录成功",
                    "真实 Bookstore 后端登录成功！"
                );

                // 临时退出登录，方便重复测试
                // 下一阶段会替换为进入主窗口
                adapter.logout();

            } else {
                statusLabel->setText("登录失败");

                statusLabel->setStyleSheet(
                    "color: #C0392B;"
                );

                QMessageBox::warning(
                    &window,
                    "登录失败",
                    "用户 ID 或密码错误"
                );
            }
        }
    );

    // 13. 输入密码后按回车也可以登录
    QObject::connect(
        passwordEdit,
        &QLineEdit::returnPressed,
        loginButton,
        &QPushButton::click
    );

    usernameEdit->setFocus();

    // 14. 显示窗口并启动事件循环
    window.show();

    return app.exec();
}
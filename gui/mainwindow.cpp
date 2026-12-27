
#include "mainwindow.hpp"
#include "bookstore_adapter.hpp"
#include "dialogs/switch_user_dialog.hpp"
#include "pages/book_page.hpp"

#include <QStringList>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QFrame>
#include <QMessageBox>
#include <QCloseEvent>
#include <QStatusBar>
#include <QStyle>
#include <QDateTime>

MainWindow::MainWindow(
    BookstoreAdapter &adapter,
    const QString &userID,
    QWidget *parent
)
    : QMainWindow(parent),
      adapter_(adapter),
      userID_(userID) {

    setWindowTitle("Bookstore - 书店管理系统");
    resize(1180, 760);
    setMinimumSize(900, 600);

    userID_ = QString::fromStdString(
        adapter_.currentUser()
    );

    privilege_ = adapter_.currentPrivilege();

    setupUi();

    applyPermissions();
}

void MainWindow::setupUi() {
    auto *central = new QWidget(this);
    central->setObjectName("mainCentral");

    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ========================
    // 左侧导航栏
    // ========================

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    auto *sidebarLayout = new QVBoxLayout(sidebar);

    sidebarLayout->setContentsMargins(16, 28, 16, 20);
    sidebarLayout->setSpacing(8);

    auto *brand = new QLabel("Bookstore");
    brand->setObjectName("sidebarBrand");

    auto *brandSubtitle = new QLabel("书 店 管 理 系 统");
    brandSubtitle->setObjectName("sidebarSubtitle");

    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(brandSubtitle);
    sidebarLayout->addSpacing(26);

    auto *menuLabel = new QLabel("功能导航");
    menuLabel->setObjectName("sidebarCaption");

    sidebarLayout->addWidget(menuLabel);

    QStringList navNames = {
        "系统首页",
        "图书查询",
        "图书购买",
        "图书管理",
        "库存管理",
        "账户管理",
        "财务统计",
        "系统日志"
    };

    for (int i = 0; i < navNames.size(); ++i) {
        auto *button = new QPushButton(navNames[i]);

        button->setObjectName("navButton");
        button->setCheckable(true);
        button->setMinimumHeight(44);
        button->setCursor(Qt::PointingHandCursor);

        navButtons_.append(button);
        sidebarLayout->addWidget(button);

        connect(
            button,
            &QPushButton::clicked,
            this,
            [this, i]() {
                switchPage(i);
            }
        );
    }

    sidebarLayout->addStretch();

    auto *version = new QLabel("BOOKSTORE  /  2026");
    version->setObjectName("sidebarCaption");

    sidebarLayout->addWidget(version);

    // ========================
    // 右侧内容区
    // ========================

    auto *content = new QWidget;
    content->setObjectName("content");

    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    // 顶部信息栏
    auto *header = new QFrame;
    header->setObjectName("header");
    header->setFixedHeight(76);

    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(28, 12, 28, 12);

    auto *systemTitle = new QLabel("书店管理工作台");
    systemTitle->setObjectName("headerTitle");

    userLabel_ = new QLabel(
        "当前账户：" + userID_ + "  |  " + privilegeText()
    );

    userLabel_->setObjectName("userLabel");
    userLabel_->setTextFormat(Qt::PlainText);

    auto *logoutButton = new QPushButton("退出登录");
    logoutButton->setObjectName("secondaryButton");
    logoutButton->setCursor(Qt::PointingHandCursor);

    headerLayout->addWidget(systemTitle);
    headerLayout->addStretch();
    headerLayout->addWidget(userLabel_);
    headerLayout->addSpacing(12);

    auto *switchButton = new QPushButton("切换账户");

    switchButton->setObjectName("secondaryButton");

    headerLayout->addWidget(switchButton);

    connect(
        switchButton,
        &QPushButton::clicked,
        this,
        &MainWindow::switchAccount
    );

    headerLayout->addWidget(logoutButton);

    connect(
        logoutButton,
        &QPushButton::clicked,
        this,
        &MainWindow::requestLogout
    );

    // ========================
    // 功能页面
    // ========================

    pages_ = new QStackedWidget;
    pages_->setObjectName("pages");

    pages_->addWidget(createDashboard());

    bookQueryPage_ = new BookPage(adapter_, false);

    bookPurchasePage_ = new BookPage(adapter_, true);

    pages_->addWidget(bookQueryPage_);

    pages_->addWidget(bookPurchasePage_);

    pages_->addWidget(createPlaceholder(
        "图书管理",
        "新建图书、选择图书及修改图书信息。"
    ));

    pages_->addWidget(createPlaceholder(
        "库存管理",
        "查看库存、录入进货数量和进货成本。"
    ));

    pages_->addWidget(createPlaceholder(
        "账户管理",
        "管理账户、修改密码及切换用户。"
    ));

    pages_->addWidget(createPlaceholder(
        "财务统计",
        "查看系统收入、支出及财务报告。"
    ));

    pages_->addWidget(createPlaceholder(
        "系统日志",
        "查看系统操作日志及员工报告。"
    ));

    contentLayout->addWidget(header);
    contentLayout->addWidget(pages_, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);

    setCentralWidget(central);

    // 底部状态栏
    statusBar()->showMessage("系统就绪");

    sessionLabel_ = new QLabel;

    sessionLabel_->setTextFormat(Qt::PlainText);

    sessionLabel_->setText(
        privilegeText() +
        "  |  登录层数：" +
        QString::number(
            static_cast<qulonglong>(
                adapter_.sessionDepth()
            )
        ) + "    "
    );

    statusBar()->addPermanentWidget(sessionLabel_);

    switchPage(0);
}

QWidget *MainWindow::createDashboard() {
    auto *page = new QWidget;

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 28, 30, 28);
    layout->setSpacing(22);

    auto *title = new QLabel("系统首页");
    title->setObjectName("pageTitle");

    auto *subtitle = new QLabel(
        "欢迎回来，" + userID_
    );

    subtitle->setObjectName("pageSubtitle");
    subtitle->setTextFormat(Qt::PlainText);

    layout->addWidget(title);
    layout->addWidget(subtitle);

    // 欢迎区域
    auto *banner = new QFrame;
    banner->setObjectName("welcomeBanner");

    auto *bannerLayout = new QVBoxLayout(banner);
    bannerLayout->setContentsMargins(28, 25, 28, 25);
    bannerLayout->setSpacing(10);

    auto *bannerTitle = new QLabel(
        "让每一本书，都有迹可循。"
    );

    bannerTitle->setObjectName("bannerTitle");
    bannerTitle->setWordWrap(true);

    auto *bannerText = new QLabel(
        "欢迎使用 Bookstore 书店管理系统，"
        "请通过左侧导航栏选择所需功能。"
    );

    bannerText->setObjectName("bannerText");
    bannerText->setWordWrap(true);

    bannerLayout->addWidget(bannerTitle);
    bannerLayout->addWidget(bannerText);

    layout->addWidget(banner);

    // 功能快捷入口
    auto *quickTitle = new QLabel("快捷操作");
    quickTitle->setObjectName("sectionTitle");

    layout->addWidget(quickTitle);

    auto *grid = new QGridLayout;
    grid->setSpacing(16);

    auto addCard = [this, grid](
        const QString &title,
        const QString &description,
        int pageIndex,
        int row,
        int column
    ) {
        auto *card = new QFrame;
        card->setObjectName("dashboardCard");

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(20, 18, 20, 18);
        cardLayout->setSpacing(10);

        auto *cardTitle = new QLabel(title);
        cardTitle->setObjectName("cardTitle");

        auto *cardDescription = new QLabel(description);
        cardDescription->setObjectName("pageSubtitle");
        cardDescription->setWordWrap(true);

        auto *button = new QPushButton("进入功能");
        button->setObjectName("secondaryButton");

        connect(
            button,
            &QPushButton::clicked,
            this,
            [this, pageIndex]() {
                switchPage(pageIndex);
            }
        );

        cardLayout->addWidget(cardTitle);
        cardLayout->addWidget(cardDescription);
        cardLayout->addStretch();
        cardLayout->addWidget(button);

        grid->addWidget(card, row, column);
    };

    addCard(
        "图书查询",
        "检索书店中的图书信息。",
        1, 0, 0
    );

    addCard(
        "图书购买",
        "选择图书并完成购买。",
        2, 0, 1
    );

    addCard(
        "账户管理",
        "维护当前账户相关信息。",
        5, 1, 0
    );

    if (privilege_ == 7) {
        addCard(
            "财务统计",
            "查看书店财务数据。",
            6, 1, 1
        );
    } else if (privilege_ >= 3) {
        addCard(
            "库存管理",
            "管理图书库存及进货。",
            4, 1, 1
        );
    }

    layout->addLayout(grid);
    layout->addStretch();

    return page;
}

QWidget *MainWindow::createPlaceholder(
    const QString &title,
    const QString &description
) {
    auto *page = new QWidget;

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 28, 30, 28);
    layout->setSpacing(16);

    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName("pageTitle");

    auto *descriptionLabel = new QLabel(description);
    descriptionLabel->setObjectName("pageSubtitle");
    descriptionLabel->setWordWrap(true);

    auto *card = new QFrame;
    card->setObjectName("dashboardCard");

    auto *cardLayout = new QVBoxLayout(card);

    auto *placeholder = new QLabel(
        "此功能将在后续阶段接入"
    );

    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setObjectName("pageSubtitle");

    cardLayout->addStretch();
    cardLayout->addWidget(placeholder);
    cardLayout->addStretch();

    layout->addWidget(titleLabel);
    layout->addWidget(descriptionLabel);
    layout->addWidget(card, 1);

    return page;
}

void MainWindow::switchPage(int index) {
    if (index < 0 || index >= pages_->count()) {
        return;
    }

    if (!canAccessPage(index)) {
        QMessageBox::warning(
            this,
            "权限不足",
            "当前账户没有访问该功能的权限。"
        );
        return;
    }

    pages_->setCurrentIndex(index);

    for (int i = 0; i < navButtons_.size(); ++i) {
        navButtons_[i]->setChecked(i == index);
    }

    // 每次进入图书页面时刷新真实数据
    if (index == 1) {
        bookQueryPage_->refresh();
    }

    if (index == 2) {
        bookPurchasePage_->refresh();
    }

    statusBar()->showMessage(
        "当前页面：" + navButtons_[index]->text()
    );
}

void MainWindow::requestLogout() {
    auto result = QMessageBox::question(
        this,
        "退出登录",
        "确定要退出当前账户吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (result != QMessageBox::Yes) {
        return;
    }

    // 存在上一层登录时，只退出当前账户
    if (adapter_.sessionDepth() > 1) {
        CommandResult logoutResult =
            adapter_.logout();

        if (!logoutResult.success) {
            QMessageBox::warning(
                this,
                "退出失败",
                "无法退出当前账户。"
            );

            return;
        }

        refreshSession();

        return;
    }

    logoutRequested_ = true;

    close();
}

bool MainWindow::logoutRequested() const {
    return logoutRequested_;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (!logoutRequested_) {
        auto result = QMessageBox::question(
            this,
            "关闭系统",
            "确定要关闭 Bookstore 吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (result != QMessageBox::Yes) {
            event->ignore();
            return;
        }
    }

    event->accept();

    emit sessionEnded();
}

QString MainWindow::privilegeText() const {
    switch (privilege_) {
        case 7:
            return "管理员";

        case 3:
            return "员工";

        case 1:
            return "顾客";

        default:
            return "游客";
    }
}

bool MainWindow::canAccessPage(int index) const {
    switch (index) {
        case 0:
            return true;

        case 1:
        case 2:
        case 5:
            return privilege_ >= 1;

        case 3:
        case 4:
            return privilege_ >= 3;

        case 6:
        case 7:
            return privilege_ == 7;

        default:
            return false;
    }
}

void MainWindow::applyPermissions() {
    for (int i = 0; i < navButtons_.size(); ++i) {
        navButtons_[i]->setVisible(
            canAccessPage(i)
        );
    }

    if (!canAccessPage(pages_->currentIndex())) {
        switchPage(0);
    }
}

void MainWindow::switchAccount() {
    SwitchUserDialog dialog(adapter_, this);

    if (dialog.exec() == QDialog::Accepted) {
        refreshSession();

        statusBar()->showMessage(
            "账户切换成功", 3000
        );
    }
}

void MainWindow::refreshSession() {
    userID_ = QString::fromStdString(
        adapter_.currentUser()
    );

    privilege_ = adapter_.currentPrivilege();

    userLabel_->setText(
        "当前账户：" + userID_ +
        "  |  " + privilegeText()
    );

    sessionLabel_->setText(
        privilegeText() +
        "  |  登录层数：" +
        QString::number(
            static_cast<qulonglong>(
                adapter_.sessionDepth()
            )
        ) + "    "
    );

    rebuildDashboard();

    applyPermissions();

    switchPage(0);
}

void MainWindow::rebuildDashboard() {
    QWidget *oldPage = pages_->widget(0);

    pages_->removeWidget(oldPage);

    oldPage->deleteLater();

    pages_->insertWidget(
        0, createDashboard()
    );
}
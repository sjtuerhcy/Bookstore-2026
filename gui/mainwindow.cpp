#include "mainwindow.hpp"
#include "bookstore_adapter.hpp"
#include "dialogs/switch_user_dialog.hpp"
#include "pages/book_page.hpp"
#include "pages/operations_page.hpp"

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
#include <QScrollArea>
#include <QStyle>
#include <QStringList>

namespace {
const QStringList names={"系统首页","图书查询","图书购买","图书管理","库存管理","账户管理","财务统计","系统日志"};
QLabel *label(const QString &text,const char *name=nullptr) {
    auto *p=new QLabel(text);
    p->setTextFormat(Qt::PlainText);
    p->setWordWrap(true);
    if(name) p->setObjectName(name);
    return p;
}
}
MainWindow::MainWindow(BookstoreAdapter &adapter,const QString &userID,QWidget *parent)
    : QMainWindow(parent),adapter_(adapter),userID_(userID) {
    setWindowTitle("Bookstore - 书店管理系统");
    resize(1180,760);
    setMinimumSize(850,570);
    setupUi();
    refreshSession();
}
void MainWindow::setupUi() {
    auto *central=new QWidget;
    central->setObjectName("mainCentral");
    auto *root=new QHBoxLayout(central);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);

    auto *sidebar=new QWidget;
    sidebar->setObjectName("sidebar");
    auto *nav=new QVBoxLayout(sidebar);
    nav->setContentsMargins(14,24,14,18);
    nav->setSpacing(7);
    nav->addWidget(label("Bookstore","sidebarBrand"));
    nav->addWidget(label("书 店 管 理 系 统","sidebarSubtitle"));
    nav->addSpacing(20);
    nav->addWidget(label("功能导航","sidebarCaption"));
    for (int i=0;i<names.size();++i) {
        auto *button=new QPushButton(names[i]);
        button->setObjectName("navButton");
        button->setCheckable(true);
        button->setMinimumHeight(38);
        button->setCursor(Qt::PointingHandCursor);
        navButtons_.append(button);
        nav->addWidget(button);
        connect(button,&QPushButton::clicked,this,[this,i]{switchPage(i);});
    }
    nav->addStretch();
    nav->addWidget(label("BOOKSTORE / 2026","sidebarCaption"));
    auto *scroll=new QScrollArea;
    scroll->setObjectName("sidebarScroll");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFixedWidth(205);
    scroll->setWidget(sidebar);
    root->addWidget(scroll);

    auto *content=new QWidget;
    content->setObjectName("content");
    auto *right=new QVBoxLayout(content);
    right->setContentsMargins(0,0,0,0);
    right->setSpacing(0);
    auto *header=new QFrame;
    header->setObjectName("header");
    auto *head=new QHBoxLayout(header);
    head->setContentsMargins(22,12,22,12);
    head->addWidget(label("书店管理工作台","headerTitle"),1);
    userLabel_=label("","userLabel");
    head->addWidget(userLabel_);
    auto *switchButton=new QPushButton("切换账户");
    auto *logoutButton=new QPushButton("退出登录");
    switchButton->setObjectName("secondaryButton");
    logoutButton->setObjectName("secondaryButton");
    head->addWidget(switchButton);
    head->addWidget(logoutButton);
    connect(switchButton,&QPushButton::clicked,this,&MainWindow::switchAccount);
    connect(logoutButton,&QPushButton::clicked,this,&MainWindow::requestLogout);
    right->addWidget(header);

    pages_=new QStackedWidget;
    pages_->setObjectName("pages");
    right->addWidget(pages_,1);
    root->addWidget(content,1);
    setCentralWidget(central);
    sessionLabel_=label("");
    statusBar()->addPermanentWidget(sessionLabel_);
}

QString MainWindow::privilegeText() const {
    switch(privilege_) {
        case 7:return "管理员";
        case 3:return "员工";
        case 1:return "顾客";
        default:return "游客";
    }
}
bool MainWindow::canAccessPage(int index) const {
    switch(index) {
        case 0:return true;
        case 1:case 2:case 5:return privilege_>=1;
        case 3:case 4:return privilege_>=3;
        case 6:case 7:return privilege_==7;
        default:return false;
    }
}
QWidget *MainWindow::createDashboard() {
    auto *page=new QWidget;
    auto *layout=new QVBoxLayout(page);
    layout->setContentsMargins(28,24,28,24);
    layout->setSpacing(15);
    layout->addWidget(label("系统首页","pageTitle"));
    layout->addWidget(label("欢迎回来，"+userID_+" · "+privilegeText(),"pageSubtitle"));
    auto *banner=new QFrame;
    banner->setObjectName("welcomeBanner");
    auto *bannerLayout=new QVBoxLayout(banner);
    bannerLayout->setContentsMargins(24,22,24,22);
    bannerLayout->addWidget(label("让每一本书，都有迹可循。","bannerTitle"));
    bannerLayout->addWidget(label("从左侧选择功能，所有业务由原有 Bookstore 后端执行。","bannerText"));
    layout->addWidget(banner);
    layout->addWidget(label("快捷操作","sectionTitle"));
    auto *grid=new QGridLayout;
    grid->setSpacing(12);
    const QVector<int> entries={1,2,5,4,6,7};
    int n=0;
    for(int index:entries) {
        if(!canAccessPage(index)) continue;
        auto *card=new QFrame;
        card->setObjectName("dashboardCard");
        auto *box=new QVBoxLayout(card);
        box->setContentsMargins(16,14,16,14);
        box->addWidget(label(names[index],"cardTitle"));
        auto *button=new QPushButton("进入功能");
        button->setObjectName("secondaryButton");
        box->addWidget(button);
        connect(button,&QPushButton::clicked,this,[this,index]{switchPage(index);});
        grid->addWidget(card,n/2,n%2);
        ++n;
    }
    layout->addLayout(grid);
    layout->addStretch();
    return page;
}

void MainWindow::rebuildPages() {
    // Recreate pages after every account switch so old privileged data is discarded.
    while(pages_->count()) {
        QWidget *old=pages_->widget(0);
        pages_->removeWidget(old);
        delete old;
    }
    bookPages_.clear();
    financePage_=nullptr;
    logPage_=nullptr;
    pages_->addWidget(createDashboard());
    const QVector<BookPage::Mode> modes={BookPage::Mode::Query,BookPage::Mode::Purchase,
                                       BookPage::Mode::Manage,BookPage::Mode::Inventory};
    for(int i=0;i<4;++i) {
        BookPage *page=nullptr;
        if(canAccessPage(i+1)) page=new BookPage(adapter_,modes[i]);
        bookPages_.append(page);
        pages_->addWidget(page?static_cast<QWidget*>(page):new QWidget);
    }
    if (canAccessPage(5)) {
        auto *accountScroll = new QScrollArea;
        accountScroll->setWidgetResizable(true);
        accountScroll->setFrameShape(QFrame::NoFrame);
        accountScroll->setWidget(new AccountPage(adapter_));
        pages_->addWidget(accountScroll);
    } else pages_->addWidget(new QWidget);
    if(canAccessPage(6)) financePage_=new ReportPage(adapter_,true);
    if(canAccessPage(7)) logPage_=new ReportPage(adapter_,false);
    pages_->addWidget(financePage_?static_cast<QWidget*>(financePage_):new QWidget);
    pages_->addWidget(logPage_?static_cast<QWidget*>(logPage_):new QWidget);
}
void MainWindow::refreshSession() {
    userID_=QString::fromStdString(adapter_.currentUser());
    privilege_=adapter_.currentPrivilege();
    userLabel_->setText("当前账户："+userID_+" | "+privilegeText());
    sessionLabel_->setText(privilegeText()+" | 登录层数："+QString::number(
        static_cast<qulonglong>(adapter_.sessionDepth()))+"   ");
    for(int i=0;i<navButtons_.size();++i)
        navButtons_[i]->setVisible(canAccessPage(i));
    rebuildPages();
    switchPage(0);
}
void MainWindow::switchPage(int index) {
    if(index<0 || index>=pages_->count() || !canAccessPage(index)) return;
    pages_->setCurrentIndex(index);
    for(int i=0;i<navButtons_.size();++i) navButtons_[i]->setChecked(i==index);
    if(index>=1 && index<=4 && bookPages_[index-1]) bookPages_[index-1]->refresh();
    if(index==6 && financePage_) financePage_->refresh();
    if(index==7 && logPage_) logPage_->refresh();
    statusBar()->showMessage("当前页面："+names[index]);
}
void MainWindow::switchAccount() {
    SwitchUserDialog dialog(adapter_,this);
    if(dialog.exec()==QDialog::Accepted) {
        refreshSession();
        statusBar()->showMessage("账户切换成功",3000);
    }
}
void MainWindow::requestLogout() {
    if(QMessageBox::question(this,"退出登录","确定退出当前账户？",
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
    if(adapter_.sessionDepth()>1) {
        if(!adapter_.logout().success) {
            QMessageBox::warning(this,"退出失败","无法退出当前账户。");
            return;
        }
        refreshSession();
        return;
    }
    logoutRequested_=true;
    close();
}
bool MainWindow::logoutRequested() const {return logoutRequested_;}
void MainWindow::closeEvent(QCloseEvent *event) {
    if(!logoutRequested_ && QMessageBox::question(this,"关闭系统","确定关闭 Bookstore？",
       QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) {
        event->ignore();return;
    }
    event->accept();
    emit sessionEnded();
}

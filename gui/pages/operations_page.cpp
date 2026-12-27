#include "operations_page.hpp"
#include "../bookstore_adapter.hpp"
#include "../dialogs/register_dialog.hpp"
#include "validation.hpp"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QFileDialog>
#include <QSaveFile>
#include <QComboBox>
#include <QFrame>
#include <QStringList>
#include <vector>
#include <functional>

namespace {
QLabel *label(const QString &value, const char *name = nullptr) {
    auto *p = new QLabel(value);
    p->setTextFormat(Qt::PlainText);
    p->setWordWrap(true);
    if (name) p->setObjectName(name);
    return p;
}
void warn(QWidget *p,const QString &text) { QMessageBox::warning(p,"操作失败",text); }
struct Field {
    QString label;
    QString initial;
    bool password = false;
    QStringList choices = {};
};
bool formDialog(QWidget *parent,const QString &title,const std::vector<Field> &fields,
                const std::function<bool(const QStringList&,QDialog*)> &submit) {
    QDialog d(parent);
    d.setWindowTitle(title);
    d.setMinimumWidth(450);
    auto *layout = new QVBoxLayout(&d);
    layout->addWidget(label(title,"pageTitle"));
    auto *form = new QFormLayout;
    std::vector<QWidget*> inputs;
    for (const auto &f:fields) {
        QWidget *w;
        if (f.choices.isEmpty()) {
            auto *edit = new QLineEdit(f.initial);
            if (f.password) edit->setEchoMode(QLineEdit::Password);
            w=edit;
        } else {
            auto *box = new QComboBox;
            box->addItems(f.choices);
            w=box;
        }
        inputs.push_back(w);
        form->addRow(f.label,w);
    }
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("确认");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");
    layout->addWidget(buttons);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&d,[&]{
        QStringList values;
        for (auto *w:inputs) {
            if (auto *edit=qobject_cast<QLineEdit*>(w)) values << edit->text();
            else values << qobject_cast<QComboBox*>(w)->currentText();
        }
        if (submit(values,&d)) d.accept();
    });
    return d.exec()==QDialog::Accepted;
}
}

AccountPage::AccountPage(BookstoreAdapter &adapter,QWidget *parent)
    : QWidget(parent),adapter_(adapter) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28,24,28,24);
    layout->setSpacing(16);
    layout->addWidget(label("账户管理","pageTitle"));
    layout->addWidget(label("当前账户："+QString::fromStdString(adapter_.currentUser()),"pageSubtitle"));
    auto addCard=[&](const QString &title,const QString &hint,const QString &action,
                     const std::function<void()> &handler) {
        auto *card=new QFrame;
        card->setObjectName("dashboardCard");
        auto *row=new QHBoxLayout(card);
        row->setContentsMargins(20,15,20,15);
        auto *text=new QVBoxLayout;
        text->addWidget(label(title,"cardTitle"));
        text->addWidget(label(hint,"pageSubtitle"));
        auto *button=new QPushButton(action);
        row->addLayout(text,1);
        row->addWidget(button);
        layout->addWidget(card);
        connect(button,&QPushButton::clicked,this,handler);
    };
    addCard("修改密码","使用目标账户原密码进行修改。","修改密码",[this]{change(false);});
    addCard("注册顾客","创建权限为 1 的普通顾客。","注册",[this]{
        RegisterDialog dialog(adapter_,this);
        dialog.exec();
    });
    if (adapter_.currentPrivilege()>=3)
        addCard("添加账户","只能创建权限低于当前账户的用户。","添加用户",[this]{add();});
    if (adapter_.currentPrivilege()==7) {
        addCard("重置密码","管理员无需原密码即可重置。","重置密码",[this]{change(true);});
        addCard("删除账户","不能删除仍在登录栈中的账户。","删除用户",[this]{remove();});
    }
    layout->addStretch();
}

void AccountPage::change(bool reset) {
    std::vector<Field> fields = {{"目标用户 ID",QString::fromStdString(adapter_.currentUser())}};
    if (!reset) fields.push_back({"原密码","",true});
    fields.push_back({"新密码","",true});
    fields.push_back({"确认新密码","",true});
    bool ok=formDialog(this,reset?"重置密码":"修改密码",fields,[&](const QStringList &v,QDialog *d){
        int i=reset?1:2;
        if (v[i]!=v[i+1] || v[i].isEmpty()) {
            warn(d,"新密码为空或两次输入不一致。"); return false;
        }
        auto result=adapter_.changePassword(v[0].toStdString(),reset?std::string():v[1].toStdString(),
            v[i].toStdString(),reset);
        if (!result.success) warn(d,"请检查目标账户、密码格式、原密码及权限。");
        return result.success;
    });
    if (ok) QMessageBox::information(this,"成功","密码已更新。");
}

void AccountPage::add() {
    const QStringList roles=adapter_.currentPrivilege()==7?QStringList{"1","3"}:QStringList{"1"};
    const std::vector<Field> fields={{"用户 ID",""},{"用户名（ASCII）",""},
        {"密码","",true},{"确认密码","",true},{"权限（1 顾客 / 3 员工）","",false,roles}};
    bool ok=formDialog(this,"添加账户",fields,[&](const QStringList &v,QDialog *d){
        if (v[2]!=v[3] || v[2].isEmpty()) { warn(d,"两次密码不一致或为空。"); return false; }
        auto result=adapter_.addUser(v[0].toStdString(),v[2].toStdString(),v[4].toStdString(),v[1].toStdString());
        if (!result.success) warn(d,"用户已存在、参数不合法或权限不足。");
        return result.success;
    });
    if (ok) QMessageBox::information(this,"成功","账户已添加。");
}

void AccountPage::remove() {
    bool ok=false;
    auto id=QInputDialog::getText(this,"删除用户","目标用户 ID",QLineEdit::Normal,"",&ok);
    if (!ok || id.isEmpty()) return;
    if (!isUserID(id.toStdString())) { warn(this,"用户 ID 不合法。"); return; }
    if (QMessageBox::question(this,"确认删除","永久删除账户 "+id+"？",
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
    if (!adapter_.deleteUser(id.toStdString()).success) {
        warn(this,"删除失败：账户不存在、仍处于登录状态或权限不足。"); return;
    }
    QMessageBox::information(this,"成功","账户已删除。");
}

ReportPage::ReportPage(BookstoreAdapter &adapter,bool finance,QWidget *parent)
    : QWidget(parent),adapter_(adapter),finance_(finance) {
    auto *layout=new QVBoxLayout(this);
    layout->setContentsMargins(28,24,28,24);
    layout->setSpacing(14);
    layout->addWidget(label(finance?"财务统计":"系统日志","pageTitle"));
    layout->addWidget(label(finance?"查看收支汇总及财务报告。":"查看后端记录的系统日志及员工报告。","pageSubtitle"));
    auto *bar=new QHBoxLayout;
    if (finance) {
        count_=new QLineEdit;
        count_->setPlaceholderText("最近 N 笔交易（留空为全部）");
        bar->addWidget(count_,1);
        auto *show=new QPushButton("查询收支");
        auto *report=new QPushButton("财务报告");
        bar->addWidget(show);
        bar->addWidget(report);
        connect(show,&QPushButton::clicked,this,[this]{showResult(0);});
        connect(count_,&QLineEdit::returnPressed,this,[this]{showResult(0);});
        connect(report,&QPushButton::clicked,this,[this]{showResult(1);});
    } else {
        auto *log=new QPushButton("系统日志");
        auto *report=new QPushButton("员工报告");
        bar->addWidget(log);
        bar->addWidget(report);
        bar->addStretch();
        connect(log,&QPushButton::clicked,this,[this]{showResult(2);});
        connect(report,&QPushButton::clicked,this,[this]{showResult(3);});
    }
    auto *save=new QPushButton("导出文本");
    save->setObjectName("secondaryButton");
    bar->addWidget(save);
    connect(save,&QPushButton::clicked,this,&ReportPage::exportText);
    layout->addLayout(bar);
    output_=new QPlainTextEdit;
    output_->setReadOnly(true);
    output_->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(output_,1);
    status_=label("尚未加载","pageSubtitle");
    layout->addWidget(status_);
}

void ReportPage::refresh() {
    if(count_) count_->clear();
    showResult(finance_?0:2);
}

void ReportPage::showResult(int type) {
    CommandResult r;
    switch(type) {
        case 0: r=adapter_.finance(count_->text().toStdString()); break;
        case 1: r=adapter_.financeReport(); break;
        case 2: r=adapter_.systemLog(); break;
        default: r=adapter_.employeeReport(); break;
    }
    output_->clear();
    if (!r.success) {
        status_->setText("查询失败");
        warn(this,"权限不足、交易笔数无效或超过实际记录数。");
        return;
    }
    output_->setPlainText(QString::fromStdString(r.output));
    status_->setText(QString::fromStdString(r.output).trimmed().isEmpty()
        ?"查询成功：没有需要显示的记录":"查询成功");
}

void ReportPage::exportText() {
    auto path=QFileDialog::getSaveFileName(this,"导出文本","report.txt","Text (*.txt);;All files (*)");
    if(path.isEmpty()) return;
    QSaveFile file(path);
    const auto bytes=output_->toPlainText().toUtf8();
    if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit()) {
        warn(this,"无法保存文件。"); return;
    }
    status_->setText("导出成功");
}

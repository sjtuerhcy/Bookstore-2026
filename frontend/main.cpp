#include "bookstore.hpp"

#include <iostream>
#include <string>

#ifndef BOOKSTORE_GUI
// 原来的 OJ 入口。CMake 默认编译这一段。
int main() {
    std::ios::sync_with_stdio(false);
    Bookstore bookstore;
    std::string line;
    while (std::getline(std::cin, line)) {
        if (!bookstore.execute(line)) {
            std::cout << "Invalid\n";
        }
        if (!bookstore.running()) {
            break;
        }
    }
    return 0;
}
#else
#include "validation.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFont>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>

#include <functional>
#include <initializer_list>
#include <limits>
#include <utility>
#include <sstream>
#include <vector>

namespace {
using Args = std::vector<std::string>;
using Fields = std::initializer_list<const char *>;

struct Result {
    bool ok;
    QString text;
};

// 后端把查询结果写到 cout。只在同步调用期间捕获，离开作用域自动恢复。
class Capture {
public:
    Capture() : previous(std::cout.rdbuf(output.rdbuf())) {}
    ~Capture() { std::cout.rdbuf(previous); }
    std::ostringstream output;
private:
    std::streambuf *previous;
};

Result execute(Bookstore &store, Args args) {
    std::string line;
    for (const auto &arg : args) {
        if (!line.empty()) line += ' ';
        line += arg;
    }
    // 检查拼接后仍是原来的参数，避免表单输入改变命令结构。
    if (line.find_first_of("\r\n\t") != std::string::npos ||
        line.find('\0') != std::string::npos || splitCommand(line) != args) {
        return {false, {}};
    }
    Capture capture;
    const bool ok = store.execute(line);
    return {ok, QString::fromStdString(capture.output.str())};
}

std::string field(const std::string &key, const std::string &value) {
    if (key == "ISBN" || key == "price") return "-" + key + "=" + value;
    return "-" + key + "=\"" + value + "\"";
}

// 通用表单。字段标记 * 表示密码，取消时不执行操作。
Args ask(QWidget &parent, const QString &title, Fields names,
         const Args &defaults = {}) {
    QDialog dialog(&parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(400);
    QFormLayout form(&dialog);
    std::vector<QLineEdit *> inputs;
    for (const char *name : names) {
        auto *input = new QLineEdit(&dialog);
        if (*name == '*') {
            input->setEchoMode(QLineEdit::Password);
            ++name;
        }
        if (inputs.size() < defaults.size()) {
            input->setText(QString::fromStdString(defaults[inputs.size()]));
        }
        form.addRow(QString::fromUtf8(name), input);
        inputs.push_back(input);
    }
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Ok)->setText("确定");
    buttons.button(QDialogButtonBox::Cancel)->setText("取消");
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return {};
    Args values;
    for (auto *input : inputs) values.push_back(input->text().toStdString());
    return values;
}

class Window : public QWidget {
public:
    explicit Window(Bookstore &backend) : store(backend) {
        setWindowTitle("Bookstore · 书店管理");
        resize(940, 650);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(24, 20, 24, 20);
        layout->setSpacing(12);
        auto *title = new QLabel("Bookstore");
        QFont font = title->font();
        font.setPointSize(22);
        font.setBold(true);
        title->setFont(font);
        layout->addWidget(title);
        layout->addWidget(session);
        layout->addWidget(accountBar());
        layout->addWidget(searchBar());
        table->setHorizontalHeaderLabels({"ISBN", "书名", "作者", "关键词", "售价", "库存"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setAlternatingRowColors(true);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        layout->addWidget(table, 1);
        layout->addWidget(bookBar());
        layout->addWidget(reportBar());
        layout->addWidget(status);
        refreshSession();
    }

private:
    struct Session { std::string user, isbn; };
    Bookstore &store;
    // 只记录界面标签与待编辑 ISBN。权限与实际会话均由后端执行。
    std::vector<Session> sessions;
    QLabel *session = new QLabel(this);
    QLabel *status = new QLabel(this);
    QTableWidget *table = new QTableWidget(0, 6, this);
    QWidget *searchTools = nullptr;
    QWidget *bookTools = nullptr;
    QWidget *reportTools = nullptr;

    void button(QBoxLayout &row, const QString &label, std::function<void()> action) {
        auto *item = new QPushButton(label);
        row.addWidget(item);
        connect(item, &QPushButton::clicked, this, std::move(action));
    }

    Result run(Args args) {
        auto result = execute(store, std::move(args));
        if (!result.ok) {
            QMessageBox::warning(this, "操作失败", "请检查输入、库存、账户状态及权限。");
        }
        return result;
    }

    // 普通命令共享这一段表单处理。空字段仅在调用方明确允许时省略。
    Result submit(const QString &title, Fields labels, Args command,
                  bool omitLastEmpty = false) {
        auto values = ask(*this, title, labels);
        if (values.empty()) return {false, {}};
        if (omitLastEmpty && values.back().empty()) values.pop_back();
        command.insert(command.end(), values.begin(), values.end());
        auto result = run(std::move(command));
        if (result.ok) status->setText(title + "成功");
        return result;
    }

    QWidget *accountBar() {
        auto *bar = new QWidget;
        auto *row = new QHBoxLayout(bar);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "登录 / 切换", [this] {
            auto values = ask(*this, "登录或切换账户", {"用户 ID", "*密码（高权限切换到低权限时可留空）"});
            if (values.empty()) return;
            Args cmd{"su", values[0]};
            if (!values[1].empty()) cmd.push_back(values[1]);
            if (run(cmd).ok) {
                sessions.push_back({values[0], {}});
                refreshSession();
            }
        });
        button(*row, "注册", [this] {
            submit("注册", {"用户 ID", "*密码", "用户名"}, {"register"});
        });
        button(*row, "退出登录", [this] {
            if (!sessions.empty() && run({"logout"}).ok) {
                sessions.pop_back();
                refreshSession();
            }
        });
        button(*row, "修改密码", [this] {
            submit("修改密码", {"用户 ID", "*原密码", "*新密码"}, {"passwd"});
        });
        button(*row, "重置密码", [this] {
            submit("重置密码", {"用户 ID", "*新密码"}, {"passwd"});
        });
        button(*row, "添加账户", [this] {
            submit("添加账户", {"用户 ID", "*密码", "权限（1 或 3）", "用户名"}, {"useradd"});
        });
        button(*row, "删除账户", [this] {
            auto values = ask(*this, "删除账户", {"要删除的用户 ID"});
            if (!values.empty() && QMessageBox::question(this, "删除账户",
                "确定删除该账户？", QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No) == QMessageBox::Yes && run({"delete", values[0]}).ok) {
                status->setText("账户已删除");
            }
        });
        return bar;
    }

    QWidget *searchBar() {
        searchTools = new QWidget;
        auto *row = new QHBoxLayout(searchTools);
        row->setContentsMargins(0, 0, 0, 0);
        auto *kind = new QComboBox;
        kind->addItems({"ISBN", "书名", "作者", "关键词"});
        auto *input = new QLineEdit;
        input->setPlaceholderText("输入完整的查询条件");
        row->addWidget(kind);
        row->addWidget(input, 1);
        auto search = [this, kind, input] {
            const char *keys[] = {"ISBN", "name", "author", "keyword"};
            showBooks({"show", field(keys[kind->currentIndex()], input->text().toStdString())});
        };
        button(*row, "查询", search);
        connect(input, &QLineEdit::returnPressed, this, search);
        button(*row, "全部图书", [this, input] { input->clear(); showBooks(); });
        return searchTools;
    }

    QWidget *bookBar() {
        bookTools = new QWidget;
        auto *row = new QHBoxLayout(bookTools);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "购买表中图书", [this] {
            auto *item = table->item(table->currentRow(), 0);
            if (!item || !table->item(table->currentRow(), 4) || table->selectedItems().isEmpty()) {
                QMessageBox::information(this, "购买", "请先在表格中选择一本图书。");
                return;
            }
            const auto isbn = item->text().toStdString();
            const auto price = table->item(table->currentRow(), 4)->text();
            auto values = ask(*this, "购买图书", {"购买数量"});
            if (values.empty()) return;
            long long quantity = 0;
            QString digits = price;
            digits.remove('.');
            bool validPrice = false;
            const auto cents = digits.toLongLong(&validPrice);
            if (!isQuantity(values[0], quantity) || quantity <= 0 || !validPrice ||
                cents < 0 || cents > std::numeric_limits<long long>::max() / quantity) {
                QMessageBox::warning(this, "购买失败", "数量无效或金额超出范围。");
                return;
            }
            auto result = run({"buy", isbn, values[0]});
            if (result.ok) {
                showBooks();
                status->setText("购买成功，成交金额 ¥" + result.text.trimmed());
            }
        });
        button(*row, "选择 / 新建图书", [this] {
            auto *item = table->item(table->currentRow(), 0);
            auto values = ask(*this, "选择 / 新建图书", {"ISBN（不存在时将创建空记录）"},
                              {item ? item->text().toStdString() : ""});
            if (!values.empty() && run({"select", values[0]}).ok) {
                sessions.back().isbn = values[0];
                refreshSession();
            }
        });
        button(*row, "修改当前图书", [this] { modifyBook(); });
        button(*row, "为当前图书进货", [this] {
            if (currentBook().empty()) return;
            if (submit("进货", {"数量", "总成本"}, {"import"}).ok) {
                showBooks();
                status->setText("进货成功");
            }
        });
        row->addStretch();
        return bookTools;
    }

    QWidget *reportBar() {
        reportTools = new QWidget;
        auto *row = new QHBoxLayout(reportTools);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "收支统计", [this] {
            displayReport("收支统计", submit("收支查询", {"最近 N 笔（留空查看全部）"},
                                             {"show", "finance"}, true));
        });
        button(*row, "财务报告", [this] { displayReport("财务报告", run({"report", "finance"})); });
        button(*row, "员工报告", [this] { displayReport("员工报告", run({"report", "employee"})); });
        button(*row, "系统日志", [this] { displayReport("系统日志", run({"log"})); });
        button(*row, "关闭", [this] { close(); });
        row->addStretch();
        return reportTools;
    }

    void showBooks(Args command = {"show"}) {
        auto result = run(std::move(command));
        if (!result.ok) return;
        table->setRowCount(0);
        for (const auto &line : result.text.split('\n', Qt::SkipEmptyParts)) {
            const auto cells = line.split('\t');
            if (cells.size() != table->columnCount()) continue;
            const int row = table->rowCount();
            table->insertRow(row);
            for (int col = 0; col < cells.size(); ++col) {
                table->setItem(row, col, new QTableWidgetItem(cells[col]));
            }
        }
        status->setText(QString("共 %1 条图书记录").arg(table->rowCount()));
    }

    std::string currentBook() {
        if (!sessions.empty() && !sessions.back().isbn.empty()) return sessions.back().isbn;
        QMessageBox::information(this, "请选择图书", "先使用“选择 / 新建图书”。");
        return {};
    }

    void modifyBook() {
        const auto oldISBN = currentBook();
        if (oldISBN.empty()) return;
        auto result = run({"show", field("ISBN", oldISBN)});
        if (!result.ok) return;
        auto text = result.text;
        if (text.endsWith('\n')) text.chop(1);
        const auto cells = text.split('\t');
        if (cells.size() != 6) {
            QMessageBox::warning(this, "修改失败", "无法读取当前图书。");
            return;
        }
        Args old;
        for (int i = 0; i < 5; ++i) old.push_back(cells[i].toStdString());
        const auto values = ask(*this, "修改图书", {"ISBN", "书名", "作者", "关键词（以 | 分隔）", "售价"}, old);
        if (values.empty()) return;
        const char *keys[] = {"ISBN", "name", "author", "keyword", "price"};
        Args command{"modify"};
        for (int i = 0; i < 5; ++i) {
            if (values[i] != old[i]) command.push_back(field(keys[i], values[i]));
        }
        if (command.size() == 1 || !run(command).ok) return;
        // 后端改 ISBN 时也会更新登录栈中所有指向旧 ISBN 的选书。
        for (auto &entry : sessions) {
            if (entry.isbn == oldISBN) entry.isbn = values[0];
        }
        refreshSession();
        status->setText("图书信息已保存");
    }

    void displayReport(const QString &title, const Result &result) {
        if (!result.ok) return;
        QDialog dialog(this);
        dialog.setWindowTitle(title);
        dialog.resize(700, 450);
        QVBoxLayout layout(&dialog);
        QPlainTextEdit output(result.text.trimmed().isEmpty() ? "暂无记录" : result.text);
        output.setReadOnly(true);
        layout.addWidget(&output);
        QPushButton closeButton("关闭");
        layout.addWidget(&closeButton);
        connect(&closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    void refreshSession() {
        const bool loggedIn = !sessions.empty();
        searchTools->setEnabled(loggedIn);
        bookTools->setEnabled(loggedIn);
        reportTools->setEnabled(loggedIn);
        table->setRowCount(0);
        status->setText("可先登录或注册账户");
        session->setTextFormat(Qt::PlainText);
        if (!loggedIn) {
            session->setText("当前账户　游客");
            return;
        }
        session->setText("当前账户　" + QString::fromStdString(sessions.back().user) +
                         "　｜　当前选书　" + QString::fromStdString(sessions.back().isbn));
        showBooks();
    }
};
} // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    // 每个 GUI 实例使用自己的数据目录锁，避免同时写入。
    QLockFile lock(".bookstore-gui.lock");
    if (!lock.tryLock(0)) {
        QMessageBox::warning(nullptr, "无法启动", "当前数据目录已被占用或不可写。");
        return 1;
    }
    Bookstore store;
    Window window(store);
    window.show();
    return app.exec();
}
#endif

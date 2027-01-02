// 【整体架构】本文件同时提供 OJ 命令行入口和 Qt GUI 入口，通过 BOOKSTORE_GUI 宏在编译期二选一。
// GUI 是原有命令式后端的适配层：用户操作 -> Args -> 命令字符串 -> Bookstore::execute -> 界面反馈。
// 【设计思路】复用业务逻辑、权限判断与存储机制，避免维护两套实现。
// 【Review 范围】这里只能验证入口与 GUI 代码；后端权限、持久化、解析规则等仍需结合对应源码确认。
#include "bookstore.hpp"

#include <iostream>
#include <string>

// 【Review 考点】条件编译，而不是运行时 if；两个 main 不会同时进入同一个编译单元。GUI 依赖也被隔离在 #else 中。
#ifndef BOOKSTORE_GUI
// 原来的 OJ 入口。CMake 默认编译这一段。
int main() {
    // 【实现原理】关闭 C++ 标准流与 C 标准流的同步，通常可减少 I/O 开销；如果混用 printf/scanf 需注意顺序。
    std::ios::sync_with_stdio(false);
    // 【设计思路】在整个命令循环中复用同一个后端对象，保留跨命令的业务状态。
    Bookstore bookstore;
    std::string line;
    // 【Review 考点】getline 按行读取，遇到 EOF 或读取失败时退出，不会因空行自行结束。
    while (std::getline(std::cin, line)) {
        // 【实现原理】命令的语义校验交给后端；前端按照 OJ 协议输出统一错误提示。
        if (!bookstore.execute(line)) {
            std::cout << "Invalid\n";
        }
        // 【实现原理】处理完命令再检查运行标志，使 quit/exit 等终止命令可结束循环（具体命令取决于后端实现）。
        if (!bookstore.running()) {
            break;
        }
    }
    return 0;
}
#else
// 【设计思路】复用后端校验接口（例如 splitCommand、isQuantity），减少前后端规则不一致。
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

// 【Review 考点】匿名命名空间赋予其中的名称内部链接，限制辅助类型和函数的可见范围，避免跨文件命名冲突。
namespace {
// 【实现原理】Args 表示尚未序列化的命令参数；Fields 用于简洁传入表单字段名，不保存其生命周期之外的引用。
using Args = std::vector<std::string>;
using Fields = std::initializer_list<const char *>;

// 【设计思路】同时返回执行成功标记和文本结果，区分成功但无输出与执行失败。
struct Result {
    bool ok;
    QString text;
};

// 后端把查询结果写到 cout。只在同步调用期间捕获，离开作用域自动恢复。
// 【Review 考点】RAII：构造时替换 cout 的 streambuf，析构时恢复。正常返回和异常栈展开均能恢复流缓冲区。
class Capture {
public:
    // 【实现原理】成员按声明顺序初始化，而非初始化列表书写顺序；output 声明在 previous 前，故此处可安全取得 output.rdbuf()。
    Capture() : previous(std::cout.rdbuf(output.rdbuf())) {}
    ~Capture() { std::cout.rdbuf(previous); }
    // 【潜在风险】重定向的是进程共享的 std::cout，不具备线程隔离；适用于当前同步调用模型。Capture 也宜显式禁用复制/移动，防止 RAII 所有权被误用。
    std::ostringstream output;
private:
    std::streambuf *previous;
};

// 【设计思路】这是 GUI 与命令式后端之间的主要适配函数。按值接收 Args 便于配合移动语义，但本函数也可考虑使用 const 引用以避免不必要的复制。
Result execute(Bookstore &store, Args args) {
    std::string line;
    // 【实现原理】参数之间插入一个空格，生成后端原本接受的命令格式。
    for (const auto &arg : args) {
        if (!line.empty()) line += ' ';
        line += arg;
    }
    // 检查拼接后仍是原来的参数，避免表单输入改变命令结构。
    // 【Review 考点】先拒绝换行、制表符、NUL，再通过重新分词与原参数逐项比较，检查序列化是否改变参数边界。|| 短路求值避免对已拒绝的输入继续解析。
    if (line.find_first_of("\r\n\t") != std::string::npos ||
        line.find('\0') != std::string::npos || splitCommand(line) != args) {
        return {false, {}};
    }
    // 【潜在风险】分词一致性检查不是完整权限或内容校验，仍依赖 splitCommand 与后端实际解析规则一致。后端异常未在 GUI 边界捕获，RAII 只能保证恢复 cout。
    Capture capture;
    // 【实现原理】后端负责执行，GUI 不直接操作数据库；捕获的文本被转换成 Qt 字符串后返回。
    const bool ok = store.execute(line);
    return {ok, QString::fromStdString(capture.output.str())};
}

// 【设计思路】统一生成 show/modify 选项语法。ISBN、price 不加引号，其他值加双引号，以匹配命令格式。
std::string field(const std::string &key, const std::string &value) {
    if (key == "ISBN" || key == "price") return "-" + key + "=" + value;
    // 【潜在风险】没有通用的引号转义机制；含引号或特殊字符的输入能否接受取决于解析器及业务校验，不应声称支持任意字符串。
    return "-" + key + "=\"" + value + "\"";
}

// 通用表单。字段标记 * 表示密码，取消时不执行操作。
// 【设计思路】抽取通用模态表单，登录、注册、修改、进货等功能可复用，减少重复 UI 代码。
Args ask(QWidget &parent, const QString &title, Fields names,
         const Args &defaults = {}) {
    // 【Review 考点】栈上的 QDialog 在函数退出时销毁；以 dialog 为父对象的输入框由 Qt 父子对象机制管理。
    QDialog dialog(&parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(400);
    QFormLayout form(&dialog);
    std::vector<QLineEdit *> inputs;
    // 【实现原理】根据字段名动态生成输入框；inputs 保持表单的字段顺序，便于后续与命令参数对应。
    for (const char *name : names) {
        auto *input = new QLineEdit(&dialog);
        // 【Review 考点】星号是内部约定，不是字段文本的一部分；Password 只控制显示方式，不代表加密或安全存储。
        if (*name == '*') {
            input->setEchoMode(QLineEdit::Password);
            ++name;
        }
        // 【实现原理】按字段顺序填入默认值，默认值不足时不访问越界，主要用于修改图书时回显原信息。
        if (inputs.size() < defaults.size()) {
            input->setText(QString::fromStdString(defaults[inputs.size()]));
        }
        form.addRow(QString::fromUtf8(name), input);
        inputs.push_back(input);
    }
    // 【Review 考点】通过 Qt 信号槽把按钮事件连接到 accept/reject。栈对象遵守逆序析构，先于 dialog 销毁。
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Ok)->setText("确定");
    buttons.button(QDialogButtonBox::Cancel)->setText("取消");
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    // 【实现原理】exec() 启动模态事件循环；取消返回空 vector。确认但字段为空时仍返回包含空字符串的 vector，由调用方或后端校验。
    if (dialog.exec() != QDialog::Accepted) return {};
    Args values;
    for (auto *input : inputs) values.push_back(input->text().toStdString());
    return values;
}

// 【设计思路】Window 负责 GUI 组装、事件处理和展示状态，不重新实现后端业务规则。
class Window : public QWidget {
public:
    // 【Review 考点】通过构造函数注入 Bookstore 引用，避免创建第二个后端实例。调用者必须保证后端比窗口活得更久。
    explicit Window(Bookstore &backend) : store(backend) {
        setWindowTitle("Bookstore · 书店管理");
        resize(940, 650);
        // 【实现原理】垂直布局管理整体区域，布局和控件通过 Qt 所有权机制管理，而非手动逐个 delete。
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
        // 【设计思路】表格列顺序与后端 show 输出协议对应；六列包含库存，但库存不通过修改表单直接编辑。
        table->setHorizontalHeaderLabels({"ISBN", "书名", "作者", "关键词", "售价", "库存"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setAlternatingRowColors(true);
        // 【Review 考点】表格只读且整行单选，避免 UI 编辑绕过后端命令、减少购买时选择歧义。
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        layout->addWidget(table, 1);
        layout->addWidget(bookBar());
        layout->addWidget(reportBar());
        layout->addWidget(status);
        // 【实现原理】所有工具栏构造完成后才刷新会话，以确保 refreshSession 使用的三个指针均已初始化。
        refreshSession();
    }

private:
    // 【设计思路】Session 仅保存用户 ID 和当前选书 ISBN；不在界面保存权限等级或登录密码。
    struct Session { std::string user, isbn; };
    Bookstore &store;
    // 只记录界面标签与待编辑 ISBN。权限与实际会话均由后端执行。
    // 【Review 考点】vector 的 push_back/pop_back 模拟 LIFO 登录栈；它是后端会话的界面镜像，不是权限判断的可信来源。
    std::vector<Session> sessions;
    // 【实现原理】这些控件在 Window 成员初始化时创建，父对象为 this；布局负责排布，父对象负责生命周期。
    QLabel *session = new QLabel(this);
    QLabel *status = new QLabel(this);
    QTableWidget *table = new QTableWidget(0, 6, this);
    QWidget *searchTools = nullptr;
    QWidget *bookTools = nullptr;
    QWidget *reportTools = nullptr;

    // 【设计思路】将按钮创建、加入布局和信号绑定封装为统一辅助函数。std::function<void()> 可接收不同 lambda。
    void button(QBoxLayout &row, const QString &label, std::function<void()> action) {
        auto *item = new QPushButton(label);
        row.addWidget(item);
        // 【Review 考点】带 this 上下文的 connect 可随上下文销毁自动断开；lambda 捕获 this 用来访问窗口状态。move 转移回调对象，而非移动窗口。
        connect(item, &QPushButton::clicked, this, std::move(action));
    }

    // 【设计思路】集中封装执行失败提示，避免每个按钮重复编写错误处理。
    Result run(Args args) {
        auto result = execute(store, std::move(args));
        if (!result.ok) {
            // 【潜在风险】错误统一归类，不能区分权限不足、参数错误、库存不足或存储失败；若后端支持结构化错误码，可改善诊断。
            QMessageBox::warning(this, "操作失败", "请检查输入、库存、账户状态及权限。");
        }
        return result;
    }

    // 普通命令共享这一段表单处理。空字段仅在调用方明确允许时省略。
    // 【设计思路】通用流程：弹出表单 -> 合并命令参数 -> 调用后端 -> 成功时更新状态栏。
    Result submit(const QString &title, Fields labels, Args command,
                  bool omitLastEmpty = false) {
        auto values = ask(*this, title, labels);
        // 【实现原理】取消时不触发业务命令；仅在调用者允许时省略末尾空字段，例如 show finance 的可选 N。
        if (values.empty()) return {false, {}};
        if (omitLastEmpty && values.back().empty()) values.pop_back();
        // 【Review 考点】insert 在已有命令前缀后追加参数；std::move(command) 允许后续按值传递时转移 vector 资源。
        command.insert(command.end(), values.begin(), values.end());
        auto result = run(std::move(command));
        if (result.ok) status->setText(title + "成功");
        return result;
    }

    // 【设计思路】账户工具栏负责登录栈操作和账户管理；敏感操作的真实授权仍应由后端执行。
    QWidget *accountBar() {
        auto *bar = new QWidget;
        auto *row = new QHBoxLayout(bar);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "登录 / 切换", [this] {
            auto values = ask(*this, "登录或切换账户", {"用户 ID", "*密码（高权限切换到低权限时可留空）"});
            if (values.empty()) return;
            // 【实现原理】su 的密码是可选参数；留空仅表示不传密码，能否免密切换由后端权限规则决定。
            Args cmd{"su", values[0]};
            if (!values[1].empty()) cmd.push_back(values[1]);
            // 【Review 考点】先执行后端命令，成功后才更新本地会话栈，避免因登录失败造成界面状态与后端分离。
            if (run(cmd).ok) {
                sessions.push_back({values[0], {}});
                refreshSession();
            }
        });
        button(*row, "注册", [this] {
            submit("注册", {"用户 ID", "*密码", "用户名"}, {"register"});
        });
        button(*row, "退出登录", [this] {
            // 【实现原理】同时检查本地会话非空与后端 logout 成功，避免空 vector 的 pop_back，并保持栈同步。
            if (!sessions.empty() && run({"logout"}).ok) {
                sessions.pop_back();
                refreshSession();
            }
        });
        // 【设计思路】修改密码与重置密码使用同一个 passwd 命令，但参数个数不同；授权由后端判断。
        button(*row, "修改密码", [this] {
            submit("修改密码", {"用户 ID", "*原密码", "*新密码"}, {"passwd"});
        });
        button(*row, "重置密码", [this] {
            submit("重置密码", {"用户 ID", "*新密码"}, {"passwd"});
        });
        // 【潜在风险】提示文本中的权限范围不是强制校验；用户仍可输入任意内容，后端必须验证权限等级及授权。
        button(*row, "添加账户", [this] {
            submit("添加账户", {"用户 ID", "*密码", "权限（1 或 3）", "用户名"}, {"useradd"});
        });
        button(*row, "删除账户", [this] {
            auto values = ask(*this, "删除账户", {"要删除的用户 ID"});
            // 【Review 考点】删除是破坏性操作，设置默认按钮为 No，并利用 && 短路确保未确认时不会执行 delete。
            if (!values.empty() && QMessageBox::question(this, "删除账户",
                "确定删除该账户？", QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No) == QMessageBox::Yes && run({"delete", values[0]}).ok) {
                status->setText("账户已删除");
            }
        });
        return bar;
    }

    // 【设计思路】搜索工具栏把显示给用户的字段名称映射为后端命令键名；不额外维护图书索引。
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
        // 【Review 考点】lambda 按值捕获两个控件指针，this 用于调用成员函数；控件随父窗口生命周期管理。
        auto search = [this, kind, input] {
            // 【潜在风险】keys 与下拉框选项顺序存在隐式耦合；若未来允许无选项状态或增删选项，应检查 currentIndex 范围并同步映射。
            const char *keys[] = {"ISBN", "name", "author", "keyword"};
            showBooks({"show", field(keys[kind->currentIndex()], input->text().toStdString())});
        };
        // 【实现原理】点击查询和输入框回车复用同一回调，全部图书按钮清空查询条件并执行默认 show。
        button(*row, "查询", search);
        connect(input, &QLineEdit::returnPressed, this, search);
        button(*row, "全部图书", [this, input] { input->clear(); showBooks(); });
        return searchTools;
    }

    // 【设计思路】图书操作统一转成 buy、select、modify、import 命令，GUI 不直接变更库存。
    QWidget *bookBar() {
        bookTools = new QWidget;
        auto *row = new QHBoxLayout(bookTools);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "购买表中图书", [this] {
            // 【Review 考点】购买要求当前行 ISBN、售价单元格存在且确实选中了表格项，避免空指针解引用和误购买。
            auto *item = table->item(table->currentRow(), 0);
            if (!item || !table->item(table->currentRow(), 4) || table->selectedItems().isEmpty()) {
                QMessageBox::information(this, "购买", "请先在表格中选择一本图书。");
                return;
            }
            // 【实现原理】先复制 ISBN 和价格，再弹出表单，避免后续使用可能失效的表格项指针。
            const auto isbn = item->text().toStdString();
            const auto price = table->item(table->currentRow(), 4)->text();
            auto values = ask(*this, "购买图书", {"购买数量"});
            if (values.empty()) return;
            // 【设计思路】金额预检查采用整数思路，避免浮点金额乘法造成精度损失，也防止有符号整数乘法溢出。
            long long quantity = 0;
            QString digits = price;
            // 【潜在风险】删除小数点等价于转成分，仅在后端固定输出两位小数的前提下成立；例如 1.2 会被读作 12 分而非 120 分。真实金额校验必须由后端负责。
            digits.remove('.');
            bool validPrice = false;
            const auto cents = digits.toLongLong(&validPrice);
            // 【Review 考点】先校验 quantity > 0，再检查 cents <= LLONG_MAX / quantity，避免直接乘法溢出及除零；依赖 || 左到右短路求值。
            if (!isQuantity(values[0], quantity) || quantity <= 0 || !validPrice ||
                cents < 0 || cents > std::numeric_limits<long long>::max() / quantity) {
                QMessageBox::warning(this, "购买失败", "数量无效或金额超出范围。");
                return;
            }
            // 【实现原理】GUI 预检查通过后仍调用后端，由后端依据真实价格和库存执行购买；不能把界面显示值当作权威数据。
            auto result = run({"buy", isbn, values[0]});
            if (result.ok) {
                // 【设计思路】成功后重新查询数据而不是手动减库存，确保展示值以实际后端状态为准。
                showBooks();
                status->setText("购买成功，成交金额 ¥" + result.text.trimmed());
            }
        });
        // 【Review 考点】表格高亮选择与后端 select 命令是两个不同概念；select 成功后才记录后端选书 ISBN。
        button(*row, "选择 / 新建图书", [this] {
            auto *item = table->item(table->currentRow(), 0);
            auto values = ask(*this, "选择 / 新建图书", {"ISBN（不存在时将创建空记录）"},
                              {item ? item->text().toStdString() : ""});
            if (!values.empty() && run({"select", values[0]}).ok) {
                // 【潜在风险】sessions.back() 要求会话栈非空。当前由工具栏禁用逻辑及后端授权间接保证；更健壮的做法是显式检查本地栈。
                sessions.back().isbn = values[0];
                refreshSession();
            }
        });
        button(*row, "修改当前图书", [this] { modifyBook(); });
        button(*row, "为当前图书进货", [this] {
            // 【实现原理】import 隐式操作后端当前选书，因此先判断本地是否记录了有效 ISBN；总成本和数量由后端验证。
            if (currentBook().empty()) return;
            if (submit("进货", {"数量", "总成本"}, {"import"}).ok) {
                showBooks();
                status->setText("进货成功");
            }
        });
        row->addStretch();
        return bookTools;
    }

    // 【设计思路】报告模块只消费后端生成的文本，不重复统计或计算财务数据。
    QWidget *reportBar() {
        reportTools = new QWidget;
        auto *row = new QHBoxLayout(reportTools);
        row->setContentsMargins(0, 0, 0, 0);
        button(*row, "收支统计", [this] {
            // 【实现原理】最近 N 笔留空时省略最后一个参数，复用 show finance 的可选参数语法。
            displayReport("收支统计", submit("收支查询", {"最近 N 笔（留空查看全部）"},
                                             {"show", "finance"}, true));
        });
        button(*row, "财务报告", [this] { displayReport("财务报告", run({"report", "finance"})); });
        button(*row, "员工报告", [this] { displayReport("员工报告", run({"report", "employee"})); });
        button(*row, "系统日志", [this] { displayReport("系统日志", run({"log"})); });
        // 【潜在风险】关闭按钮位于 reportTools 中，游客状态下也会被禁用；仍可通过窗口系统关闭按钮退出。可将关闭操作独立于报告权限区域。
        button(*row, "关闭", [this] { close(); });
        row->addStretch();
        return reportTools;
    }

    // 【设计思路】默认参数为 show；搜索和刷新统一复用结果解析与表格填充逻辑。
    void showBooks(Args command = {"show"}) {
        auto result = run(std::move(command));
        // 【Review 考点】失败时直接返回，保留当前显示的数据；其好处是不清空成功查询结果，但也可能使用户误以为表格已刷新。
        if (!result.ok) return;
        // 【实现原理】成功后清空旧行；按换行拆记录、按制表符拆字段，仅接受六列的记录。QTableWidget 接管 setItem 插入项的所有权。
        table->setRowCount(0);
        for (const auto &line : result.text.split('\n', Qt::SkipEmptyParts)) {
            const auto cells = line.split('\t');
            // 【潜在风险】这是对文本输出格式的隐式依赖；格式异常的行被静默跳过。若后端可扩展，结构化查询结果会更稳健。
            if (cells.size() != table->columnCount()) continue;
            const int row = table->rowCount();
            table->insertRow(row);
            for (int col = 0; col < cells.size(); ++col) {
                table->setItem(row, col, new QTableWidgetItem(cells[col]));
            }
        }
        // 【实现原理】状态栏展示实际插入表格的记录数，并不一定等于后端返回行数（异常行会被跳过）。
        status->setText(QString("共 %1 条图书记录").arg(table->rowCount()));
    }

    // 【设计思路】集中检查当前选书状态，修改与进货共享；空字符串是无选书的哨兵值。
    std::string currentBook() {
        if (!sessions.empty() && !sessions.back().isbn.empty()) return sessions.back().isbn;
        QMessageBox::information(this, "请选择图书", "先使用“选择 / 新建图书”。");
        return {};
    }

    // 【设计思路】修改图书采用读旧值 -> 表单回显 -> 计算差异 -> 提交 modify -> 同步会话的流程。
    void modifyBook() {
        const auto oldISBN = currentBook();
        if (oldISBN.empty()) return;
        // 【实现原理】按当前 ISBN 从后端重新读取，而非直接使用可能过时的表格显示。
        auto result = run({"show", field("ISBN", oldISBN)});
        if (!result.ok) return;
        auto text = result.text;
        // 【潜在风险】只移除一个尾部换行，默认后端返回单条六列记录；若输出格式改变、附加日志或多余换行，此处可能无法正确解析。
        if (text.endsWith('\n')) text.chop(1);
        const auto cells = text.split('\t');
        if (cells.size() != 6) {
            QMessageBox::warning(this, "修改失败", "无法读取当前图书。");
            return;
        }
        // 【实现原理】提取前五列作为可编辑字段，排除第六列库存；库存应通过 buy/import 改变。
        Args old;
        for (int i = 0; i < 5; ++i) old.push_back(cells[i].toStdString());
        const auto values = ask(*this, "修改图书", {"ISBN", "书名", "作者", "关键词（以 | 分隔）", "售价"}, old);
        if (values.empty()) return;
        // 【Review 考点】只提交发生改变的字段，减少无效修改；keys 与表单字段顺序必须严格一致。
        const char *keys[] = {"ISBN", "name", "author", "keyword", "price"};
        Args command{"modify"};
        for (int i = 0; i < 5; ++i) {
            if (values[i] != old[i]) command.push_back(field(keys[i], values[i]));
        }
        // 【实现原理】没有字段改变时直接返回，不向后端发送空 modify；后端失败时同样不更新本地会话状态。
        if (command.size() == 1 || !run(command).ok) return;
        // 后端改 ISBN 时也会更新登录栈中所有指向旧 ISBN 的选书。
        // 【Review 考点】同步整个本地登录栈而非仅栈顶，使旧 ISBN 改名后，之前挂起的会话恢复时仍指向新 ISBN。依赖后端确实执行同样的更新规则。
        for (auto &entry : sessions) {
            if (entry.isbn == oldISBN) entry.isbn = values[0];
        }
        // 【潜在风险】刷新会话会调用 showBooks 并清除原搜索结果；如果后端修改成功但刷新失败，最终状态栏仍会显示保存成功，应区分写入结果与刷新结果。
        refreshSession();
        status->setText("图书信息已保存");
    }

    // 【设计思路】报告使用独立模态只读文本窗口，不将报告内容误当成可编辑业务数据。
    void displayReport(const QString &title, const Result &result) {
        if (!result.ok) return;
        QDialog dialog(this);
        dialog.setWindowTitle(title);
        dialog.resize(700, 450);
        QVBoxLayout layout(&dialog);
        // 【实现原理】trimmed 仅用于判断文本是否为空；非空时保留原始结果（包括换行和格式）。
        QPlainTextEdit output(result.text.trimmed().isEmpty() ? "暂无记录" : result.text);
        output.setReadOnly(true);
        layout.addWidget(&output);
        QPushButton closeButton("关闭");
        layout.addWidget(&closeButton);
        connect(&closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    // 【设计思路】集中刷新登录状态、功能区可用性、选书标签和图书表格，减少各回调自行维护界面状态。
    void refreshSession() {
        const bool loggedIn = !sessions.empty();
        // 【Review 考点】这里只判断是否登录，不按具体权限隐藏按钮。所有已登录账户都可能看到管理功能，但后端应拒绝未授权操作。
        searchTools->setEnabled(loggedIn);
        bookTools->setEnabled(loggedIn);
        reportTools->setEnabled(loggedIn);
        table->setRowCount(0);
        status->setText("可先登录或注册账户");
        // 【Review 考点】PlainText 避免 QLabel 自动识别用户 ID 或 ISBN 中的富文本标记。
        session->setTextFormat(Qt::PlainText);
        if (!loggedIn) {
            session->setText("当前账户　游客");
            return;
        }
        // 【实现原理】只展示栈顶用户与选书，退出后可恢复上一个会话的展示状态。
        session->setText("当前账户　" + QString::fromStdString(sessions.back().user) +
                         "　｜　当前选书　" + QString::fromStdString(sessions.back().isbn));
        // 【潜在风险】所有刷新都是同步后端调用；数据量较大或磁盘 I/O 较慢时可能阻塞 GUI 事件循环。
        showBooks();
    }
};
} // namespace

// 【Review 考点】Qt GUI 需要 QApplication 管理事件循环及应用级资源，并且应在创建 QWidget 前构造。
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    // 每个 GUI 实例使用自己的数据目录锁，避免同时写入。
    // 【设计思路】QLockFile 尝试防止使用同一工作目录和锁文件的 GUI 实例并发运行；tryLock(0) 表示不等待锁释放。
    QLockFile lock(".bookstore-gui.lock");
    // 【潜在风险】锁路径相对于当前工作目录；只有同样遵守该锁协议的进程才被约束。OJ 入口没有此锁，不能声称已解决所有并发写入问题。
    if (!lock.tryLock(0)) {
        QMessageBox::warning(nullptr, "无法启动", "当前数据目录已被占用或不可写。");
        return 1;
    }
    // 【Review 考点】对象按构造逆序析构：window -> store -> lock -> app，确保窗口引用的后端仍有效，并让锁覆盖 store 的生命周期。
    Bookstore store;
    Window window(store);
    window.show();
    // 【实现原理】进入 Qt 主事件循环，处理用户点击、窗口绘制和关闭等事件；退出时自动销毁栈上对象。
    return app.exec();
}
// 【整体总结】本实现的核心权衡：用文本命令适配与输出捕获降低改造成本，代价是对文本协议、同步执行和会话镜像一致性的依赖。
#endif

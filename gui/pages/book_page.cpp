#include "book_page.hpp"
#include "../bookstore_adapter.hpp"
#include "validation.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialog>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QAbstractItemView>
#include <algorithm>
#include <limits>

namespace {
QLabel *plainLabel(const QString &text) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}
QStringList parseLine(QString line) {
    if (line.endsWith('\r')) line.chop(1);
    auto parts = line.split('\t', Qt::KeepEmptyParts);
    return parts.size() == 6 ? parts : QStringList{};
}
void failure(QWidget *parent, const QString &message) {
    QMessageBox::warning(parent, "操作失败", message);
}
bool confirm(QWidget *parent, const QString &message) {
    return QMessageBox::question(parent, "请确认", message,
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}
}

BookPage::BookPage(BookstoreAdapter &adapter, Mode mode, QWidget *parent)
    : QWidget(parent), adapter_(adapter), mode_(mode) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);
    const QString title = mode == Mode::Query ? "图书查询" :
        mode == Mode::Purchase ? "图书购买" :
        mode == Mode::Manage ? "图书管理" : "库存管理";
    auto *heading = new QLabel(title);
    heading->setObjectName("pageTitle");
    auto *hint = plainLabel(mode == Mode::Query || mode == Mode::Purchase
        ? "支持 ISBN、书名、作者及单个关键词的精确查询。"
        : "先选择图书；当前选书由后端登录会话保存。新建图书的库存初始为零。");
    hint->setObjectName("pageSubtitle");
    layout->addWidget(heading);
    layout->addWidget(hint);

    filter_ = new QComboBox;
    filter_->addItem("全部图书", "");
    filter_->addItem("ISBN", "ISBN");
    filter_->addItem("书名", "name");
    filter_->addItem("作者", "author");
    filter_->addItem("关键词", "keyword");
    search_ = new QLineEdit;
    search_->setPlaceholderText("请输入完整查询条件");
    search_->setEnabled(false);
    auto *query = new QPushButton("查询");
    auto *reset = new QPushButton("重置");
    reset->setObjectName("secondaryButton");
    auto *bar = new QHBoxLayout;
    bar->addWidget(filter_);
    bar->addWidget(search_, 1);
    bar->addWidget(query);
    bar->addWidget(reset);
    layout->addLayout(bar);

    selected_ = plainLabel("");
    selected_->setObjectName("pageSubtitle");
    selected_->setVisible(mode == Mode::Manage || mode == Mode::Inventory);
    layout->addWidget(selected_);

    table_ = new QTableWidget;
    table_->setColumnCount(6);
    table_->setHorizontalHeaderLabels({"ISBN","书名","作者","关键词","售价","库存"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->verticalHeader()->hide();
    table_->verticalHeader()->setDefaultSectionSize(42);
    auto *header = table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    layout->addWidget(table_, 1);

    auto *actions = new QHBoxLayout;
    status_ = plainLabel("尚未加载");
    status_->setObjectName("pageSubtitle");
    actions->addWidget(status_, 1);

    if (mode == Mode::Purchase) {
        rowAction_ = new QPushButton("购买选中图书");
        actions->addWidget(rowAction_);
        connect(rowAction_, &QPushButton::clicked, this, &BookPage::buySelected);
        connect(table_, &QTableWidget::cellDoubleClicked, this,
                [this](int, int){ buySelected(); });
    }
    if (mode == Mode::Manage || mode == Mode::Inventory) {
        rowAction_ = new QPushButton("选择表中图书");
        rowAction_->setObjectName("secondaryButton");
        actions->addWidget(rowAction_);
        connect(rowAction_, &QPushButton::clicked, this, &BookPage::selectRow);
        if (mode == Mode::Manage) {
            auto *create = new QPushButton("选择 / 新建 ISBN");
            create->setObjectName("secondaryButton");
            actions->addWidget(create);
            connect(create, &QPushButton::clicked, this, &BookPage::selectOrCreate);
            editAction_ = new QPushButton("修改当前图书");
            connect(editAction_, &QPushButton::clicked, this, &BookPage::editSelected);
        } else {
            editAction_ = new QPushButton("为当前图书进货");
            connect(editAction_, &QPushButton::clicked, this, &BookPage::importSelected);
        }
        actions->addWidget(editAction_);
    }
    layout->addLayout(actions);

    connect(query, &QPushButton::clicked, this, &BookPage::load);
    connect(reset, &QPushButton::clicked, this, &BookPage::refresh);
    connect(search_, &QLineEdit::returnPressed, this, &BookPage::load);
    connect(filter_, &QComboBox::currentIndexChanged, this, [this](int index) {
        search_->setEnabled(index != 0);
        if (index == 0) search_->clear();
    });
    connect(table_, &QTableWidget::itemSelectionChanged, this, &BookPage::updateActions);
    updateActions();
}

void BookPage::refresh() {
    filter_->setCurrentIndex(0);
    search_->clear();
    load();
}

void BookPage::load() {
    const auto field = filter_->currentData().toString();
    auto result = field.isEmpty() ? adapter_.showBooks()
        : adapter_.searchBooks(field.toStdString(), search_->text().toStdString());
    table_->setRowCount(0);
    if (!result.success) {
        status_->setText("查询失败");
        updateActions();
        failure(this, "查询条件无效或权限不足。");
        return;
    }
    int skipped = 0;
    for (const auto &line : QString::fromStdString(result.output).split('\n', Qt::SkipEmptyParts)) {
        auto parts = parseLine(line);
        if (parts.isEmpty()) { ++skipped; continue; }
        const int r = table_->rowCount();
        table_->insertRow(r);
        for (int c=0; c<6; ++c) {
            auto *item = new QTableWidgetItem(parts[c]);
            if (c >= 4) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            table_->setItem(r,c,item);
        }
    }
    table_->clearSelection();
    status_->setText(QString("共 %1 条图书记录").arg(table_->rowCount()) +
        (skipped ? QString("；%1 条格式异常").arg(skipped) : QString()));
    updateActions();
}

QStringList BookPage::currentRow() const {
    if (table_->selectedItems().isEmpty() || table_->currentRow() < 0) return {};
    QStringList values;
    for (int c=0; c<6; ++c) {
        auto *item = table_->item(table_->currentRow(),c);
        if (!item) return {};
        values << item->text();
    }
    return values;
}

void BookPage::updateActions() {
    auto row = currentRow();
    auto isbn = QString::fromStdString(adapter_.selectedISBN());
    selected_->setText(isbn.isEmpty() ? "当前未选择图书" : "当前选书：" + isbn);
    if (rowAction_) {
        bool enabled = !row.isEmpty();
        if (mode_ == Mode::Purchase)
            enabled = enabled && row[5].toLongLong() > 0;
        rowAction_->setEnabled(enabled);
    }
    if (editAction_) editAction_->setEnabled(!isbn.isEmpty());
}

void BookPage::selectOrCreate() {
    bool ok = false;
    auto isbn = QInputDialog::getText(this, "选择或新建图书", "ISBN（不存在则创建空白记录）",
                                    QLineEdit::Normal, "", &ok);
    if (!ok) return;
    if (!isISBN(isbn.toStdString())) { failure(this,"ISBN 格式不合法。"); return; }
    auto query = adapter_.searchBooks("ISBN", isbn.toStdString());
    if (!query.success) { failure(this,"无法查询该 ISBN。"); return; }
    if (QString::fromStdString(query.output).trimmed().isEmpty() &&
        !confirm(this,"该 ISBN 尚不存在。确认创建空白图书记录？")) return;
    if (!adapter_.selectBook(isbn.toStdString()).success) {
        failure(this,"选择或创建失败。"); return;
    }
    refresh();
}

void BookPage::selectRow() {
    auto row = currentRow();
    if (row.isEmpty()) return;
    if (!adapter_.selectBook(row[0].toStdString()).success) {
        failure(this,"选择失败。"); return;
    }
    updateActions();
    status_->setText("已选择：" + row[0]);
}

QStringList BookPage::selectedRecord() {
    auto isbn = adapter_.selectedISBN();
    if (isbn.empty()) return {};
    auto result = adapter_.searchBooks("ISBN",isbn);
    if (!result.success) return {};
    for (const auto &line : QString::fromStdString(result.output).split('\n', Qt::SkipEmptyParts)) {
        auto fields = parseLine(line);
        if (!fields.isEmpty() && fields[0].toStdString() == isbn) return fields;
    }
    return {};
}

void BookPage::editSelected() {
    auto old = selectedRecord();
    if (old.isEmpty()) { failure(this,"请先选择有效图书。"); return; }
    QDialog dialog(this);
    dialog.setWindowTitle("修改图书");
    dialog.setMinimumWidth(480);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    const QStringList labels = {"ISBN","书名","作者","关键词（以 | 分隔）","售价"};
    const std::vector<std::string> keys = {"ISBN","name","author","keyword","price"};
    std::vector<QLineEdit*> edits;
    for (int i=0;i<5;++i) {
        auto *edit = new QLineEdit(old[i]);
        edits.push_back(edit);
        form->addRow(labels[i],edit);
    }
    layout->addWidget(plainLabel("仅提交发生变化的字段。请遵守原系统的字符和长度限制。"));
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    if (auto *b=buttons->button(QDialogButtonBox::Save)) b->setText("保存");
    if (auto *b=buttons->button(QDialogButtonBox::Ok)) b->setText("确认");
    if (auto *b=buttons->button(QDialogButtonBox::Cancel)) b->setText("取消");
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&] {
        std::vector<std::pair<std::string,std::string>> changes;
        for (int i=0;i<5;++i)
            if (edits[i]->text()!=old[i]) changes.emplace_back(keys[i],edits[i]->text().toStdString());
        if (changes.empty()) { dialog.reject(); return; }
        if (!adapter_.modifyBook(changes).success) {
            failure(&dialog,"修改失败：格式不合法、ISBN 冲突或权限不足。"); return;
        }
        dialog.accept();
    });
    if (dialog.exec()==QDialog::Accepted) {
        refresh();
        QMessageBox::information(this,"修改成功","图书资料已更新。");
    }
}

void BookPage::importSelected() {
    auto row = selectedRecord();
    if (row.isEmpty()) { failure(this,"请先选择有效图书。"); return; }
    QDialog dialog(this);
    dialog.setWindowTitle("图书进货");
    dialog.setMinimumWidth(430);
    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(plainLabel("当前图书：" + row[0] + "  " + row[1]));
    layout->addWidget(plainLabel("现有库存：" + row[5]));
    auto *form = new QFormLayout;
    auto *quantity = new QSpinBox;
    quantity->setRange(1,std::numeric_limits<int>::max());
    auto *cost = new QLineEdit;
    cost->setPlaceholderText("例如 120.00");
    form->addRow("进货数量",quantity);
    form->addRow("总成本（非单价）",cost);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    if (auto *b=buttons->button(QDialogButtonBox::Save)) b->setText("保存");
    if (auto *b=buttons->button(QDialogButtonBox::Ok)) b->setText("确认");
    if (auto *b=buttons->button(QDialogButtonBox::Cancel)) b->setText("取消");
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
        long long costCents = 0;
        if (!isTotalCost(cost->text().toStdString(),costCents) || costCents <= 0) {
            failure(&dialog,"请输入合法的正数总成本，最多两位小数。"); return;
        }
        if (!confirm(&dialog,QString("确认进货 %1 本，总成本 %2？")
            .arg(quantity->value()).arg(cost->text()))) return;
        if (!adapter_.importStock(quantity->value(),cost->text().toStdString()).success) {
            failure(&dialog,"进货失败：请检查数量、总成本及当前选书。"); return;
        }
        dialog.accept();
    });
    if (dialog.exec()==QDialog::Accepted) {
        refresh();
        QMessageBox::information(this,"进货成功","库存和财务记录已更新。");
    }
}

void BookPage::buySelected() {
    auto row = currentRow();
    if (row.isEmpty()) return;
    bool ok = false;
    auto stock = row[5].toLongLong(&ok);
    if (!ok || stock <= 0) { failure(this,"库存不足。"); return; }
    QDialog dialog(this);
    dialog.setWindowTitle("确认购买");
    dialog.setMinimumWidth(420);
    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(plainLabel(row[0] + "  " + row[1]));
    auto *form = new QFormLayout;
    auto *quantity = new QSpinBox;
    quantity->setRange(1,static_cast<int>(std::min<qlonglong>(stock,std::numeric_limits<int>::max())));
    auto *total = plainLabel("");
    total->setObjectName("cardTitle");
    QString digits = row[4];
    const bool formatOk = digits.count('.') == 1 &&
        digits.indexOf('.') == digits.size()-3;
    digits.remove('.');
    bool amountOk = false;
    const long long cents = digits.toLongLong(&amountOk);
    const bool validPrice = formatOk && amountOk && cents >= 0;
    auto update = [=] {
        if (!validPrice || (cents && quantity->value() > std::numeric_limits<long long>::max()/cents)) {
            total->setText("金额超出范围");
        } else {
            total->setText("¥ " + QString::fromStdString(moneyText(cents*quantity->value())));
        }
    };
    connect(quantity,&QSpinBox::valueChanged,&dialog,[update](int){update();});
    update();
    form->addRow("单价",plainLabel("¥ "+row[4]));
    form->addRow("剩余库存",plainLabel(row[5]));
    form->addRow("购买数量",quantity);
    form->addRow("预计金额",total);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    if (auto *b=buttons->button(QDialogButtonBox::Save)) b->setText("保存");
    if (auto *b=buttons->button(QDialogButtonBox::Ok)) b->setText("确认");
    if (auto *b=buttons->button(QDialogButtonBox::Cancel)) b->setText("取消");
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    QString actual;
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
        if (!validPrice || (cents && quantity->value() > std::numeric_limits<long long>::max()/cents)) {
            failure(&dialog,"金额超出范围。"); return;
        }
        auto result = adapter_.buyBook(row[0].toStdString(),quantity->value());
        if (!result.success) { failure(&dialog,"购买失败：库存不足或权限不足。"); return; }
        actual = QString::fromStdString(result.output).trimmed();
        dialog.accept();
    });
    if (dialog.exec()==QDialog::Accepted) {
        refresh();
        QMessageBox::information(this,"购买成功","实际成交金额：¥ "+actual);
    }
}

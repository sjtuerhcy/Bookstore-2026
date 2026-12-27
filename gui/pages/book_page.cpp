
#include "book_page.hpp"
#include "../bookstore_adapter.hpp"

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
#include <QAbstractItemView>
#include <QDialog>
#include <QSpinBox>
#include <QStringList>

#include <limits>

BookPage::BookPage(
    BookstoreAdapter &adapter,
    bool purchaseMode,
    QWidget *parent
)
    : QWidget(parent),
      adapter_(adapter),
      purchaseMode_(purchaseMode) {

    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(30, 28, 30, 28);
    layout->setSpacing(18);

    // 页面标题
    auto *title = new QLabel(
        purchaseMode_ ? "图书购买" : "图书查询"
    );

    title->setObjectName("pageTitle");

    auto *subtitle = new QLabel(
        purchaseMode_
            ? "选择需要购买的图书并输入购买数量。"
            : "浏览书店中的图书，支持多种条件查询。"
    );

    subtitle->setObjectName("pageSubtitle");

    // 搜索区域
    filterBox_ = new QComboBox;

    filterBox_->addItem("全部图书", "");
    filterBox_->addItem("ISBN", "ISBN");
    filterBox_->addItem("书名", "name");
    filterBox_->addItem("作者", "author");
    filterBox_->addItem("关键词", "keyword");

    filterBox_->setMinimumWidth(125);

    searchEdit_ = new QLineEdit;

    searchEdit_->setPlaceholderText(
        "请输入完整的查询内容"
    );

    searchEdit_->setEnabled(false);

    auto *searchButton = new QPushButton("查询");

    auto *refreshButton = new QPushButton("重置");
    refreshButton->setObjectName("secondaryButton");

    auto *searchLayout = new QHBoxLayout;

    searchLayout->setSpacing(12);

    searchLayout->addWidget(filterBox_);
    searchLayout->addWidget(searchEdit_, 1);
    searchLayout->addWidget(searchButton);
    searchLayout->addWidget(refreshButton);

    // 图书数据表格
    table_ = new QTableWidget;

    table_->setColumnCount(6);

    table_->setHorizontalHeaderLabels({
        "ISBN",
        "书名",
        "作者",
        "关键词",
        "售价",
        "库存"
    });

    table_->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    table_->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    table_->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    table_->setAlternatingRowColors(true);

    table_->setShowGrid(false);

    table_->verticalHeader()->setVisible(false);

    table_->verticalHeader()->setDefaultSectionSize(42);

    auto *header = table_->horizontalHeader();

    header->setSectionResizeMode(
        QHeaderView::ResizeToContents
    );

    header->setSectionResizeMode(
        1, QHeaderView::Stretch
    );

    header->setSectionResizeMode(
        3, QHeaderView::Stretch
    );

    // 底部状态栏
    statusLabel_ = new QLabel("尚未加载图书");

    statusLabel_->setObjectName("pageSubtitle");

    buyButton_ = new QPushButton("购买选中图书");

    buyButton_->setEnabled(false);

    buyButton_->setVisible(purchaseMode_);

    auto *bottomLayout = new QHBoxLayout;

    bottomLayout->addWidget(statusLabel_);
    bottomLayout->addStretch();
    bottomLayout->addWidget(buyButton_);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addLayout(searchLayout);
    layout->addWidget(table_, 1);
    layout->addLayout(bottomLayout);

    // 查询按钮
    connect(
        searchButton,
        &QPushButton::clicked,
        this,
        &BookPage::search
    );

    // 回车查询
    connect(
        searchEdit_,
        &QLineEdit::returnPressed,
        this,
        &BookPage::search
    );

    // 重置查询
    connect(
        refreshButton,
        &QPushButton::clicked,
        this,
        &BookPage::refresh
    );

    // 查询类型切换
    connect(
        filterBox_,
        &QComboBox::currentIndexChanged,
        this,
        [this](int index) {
            searchEdit_->setEnabled(index != 0);

            if (index == 0) {
                searchEdit_->clear();
            }
        }
    );

    // 表格选择变化
    connect(
        table_,
        &QTableWidget::itemSelectionChanged,
        this,
        &BookPage::updateSelection
    );

    // 购买按钮
    connect(
        buyButton_,
        &QPushButton::clicked,
        this,
        &BookPage::buySelectedBook
    );

    // 双击图书进入购买弹窗
    connect(
        table_,
        &QTableWidget::cellDoubleClicked,
        this,
        [this](int, int) {
            if (purchaseMode_) {
                buySelectedBook();
            }
        }
    );
}

void BookPage::refresh() {
    filterBox_->setCurrentIndex(0);
    searchEdit_->clear();

    search();
}

void BookPage::search() {
    CommandResult result;

    if (filterBox_->currentIndex() == 0) {
        result = adapter_.showBooks();
    } else {
        QString value = searchEdit_->text();

        if (value.isEmpty()) {
            QMessageBox::warning(
                this,
                "查询失败",
                "请输入查询内容"
            );
            return;
        }

        result = adapter_.searchBooks(
            filterBox_->currentData()
                .toString().toStdString(),
            value.toStdString()
        );
    }

    if (!result.success) {
        table_->setRowCount(0);

        statusLabel_->setText("查询失败");

        QMessageBox::warning(
            this,
            "查询失败",
            "查询条件不合法或当前账户权限不足"
        );

        return;
    }

    displayBooks(result.output);
}

void BookPage::displayBooks(
    const std::string &output
) {
    table_->setSortingEnabled(false);
    table_->clearContents();
    table_->setRowCount(0);

    QString text = QString::fromStdString(output);

    QStringList lines = text.split(
        '\n', Qt::SkipEmptyParts
    );

    for (const QString &rawLine : lines) {
        QString line = rawLine;

        if (line.endsWith('\r')) {
            line.chop(1);
        }

        QStringList fields = line.split(
            '\t', Qt::KeepEmptyParts
        );

        if (fields.size() != 6) {
            continue;
        }

        int row = table_->rowCount();

        table_->insertRow(row);

        for (int column = 0;
             column < 6;
             ++column) {

            auto *item = new QTableWidgetItem(
                fields[column]
            );

            if (column == 4 || column == 5) {
                item->setTextAlignment(
                    Qt::AlignRight |
                    Qt::AlignVCenter
                );
            }

            table_->setItem(row, column, item);
        }
    }

    table_->clearSelection();

    statusLabel_->setText(
        QString("共 %1 条图书记录")
            .arg(table_->rowCount())
    );

    updateSelection();
}

void BookPage::updateSelection() {
    int row = table_->currentRow();

    bool available = false;

    if (row >= 0 &&
        !table_->selectedItems().isEmpty() &&
        table_->item(row, 5)) {

        bool ok = false;

        auto stock = table_->item(row, 5)
            ->text().toLongLong(&ok);

        available = ok && stock > 0;
    }

    buyButton_->setEnabled(
        purchaseMode_ && available
    );
}

void BookPage::buySelectedBook() {
    int row = table_->currentRow();

    if (row < 0 ||
        table_->selectedItems().isEmpty()) {
        QMessageBox::warning(
            this,
            "购买失败",
            "请先选择一本图书"
        );
        return;
    }

    for (int column = 0; column < 6; ++column) {
        if (!table_->item(row, column)) {
            return;
        }
    }

    QString isbn = table_->item(row, 0)->text();
    QString name = table_->item(row, 1)->text();

    bool priceOk = false;
    bool stockOk = false;

    double price = table_->item(row, 4)
        ->text().toDouble(&priceOk);

    qlonglong stock = table_->item(row, 5)
        ->text().toLongLong(&stockOk);

    if (!priceOk || !stockOk || stock <= 0) {
        QMessageBox::warning(
            this,
            "购买失败",
            "当前图书库存不足或数据异常"
        );
        return;
    }

    // 购买确认弹窗
    QDialog dialog(this);

    dialog.setWindowTitle("购买图书");
    dialog.setMinimumWidth(440);

    auto *layout = new QVBoxLayout(&dialog);

    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(16);

    auto *title = new QLabel("确认购买");
    title->setObjectName("pageTitle");

    auto *bookLabel = new QLabel(name);
    bookLabel->setWordWrap(true);
    bookLabel->setTextFormat(Qt::PlainText);

    auto *isbnLabel = new QLabel(isbn);
    isbnLabel->setTextFormat(Qt::PlainText);

    auto *priceLabel = new QLabel(
        QString("¥ %1").arg(price, 0, 'f', 2)
    );

    auto *stockLabel = new QLabel(
        QString::number(stock)
    );

    auto *quantityBox = new QSpinBox;

    int maximum = stock >
        std::numeric_limits<int>::max()
            ? std::numeric_limits<int>::max()
            : static_cast<int>(stock);

    quantityBox->setRange(1, maximum);

    auto *totalLabel = new QLabel;

    totalLabel->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
        "color: #286B53;"
    );

    auto updateTotal = [=]() {
        totalLabel->setText(
            QString("¥ %1").arg(
                price * quantityBox->value(),
                0, 'f', 2
            )
        );
    };

    updateTotal();

    connect(
        quantityBox,
        &QSpinBox::valueChanged,
        &dialog,
        [updateTotal](int) {
            updateTotal();
        }
    );

    auto *form = new QFormLayout;

    form->setSpacing(14);

    form->addRow("图书", bookLabel);
    form->addRow("ISBN", isbnLabel);
    form->addRow("单价", priceLabel);
    form->addRow("剩余库存", stockLabel);
    form->addRow("购买数量", quantityBox);
    form->addRow("预计金额", totalLabel);

    auto *cancelButton = new QPushButton("取消");

    cancelButton->setObjectName("secondaryButton");

    auto *confirmButton = new QPushButton("确认购买");

    auto *buttons = new QHBoxLayout;

    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(confirmButton);

    layout->addWidget(title);
    layout->addLayout(form);
    layout->addLayout(buttons);

    connect(
        cancelButton,
        &QPushButton::clicked,
        &dialog,
        &QDialog::reject
    );

    connect(
        confirmButton,
        &QPushButton::clicked,
        &dialog,
        &QDialog::accept
    );

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    CommandResult result = adapter_.buyBook(
        isbn.toStdString(),
        quantityBox->value()
    );

    if (!result.success) {
        QMessageBox::warning(
            this,
            "购买失败",
            "库存不足、图书不存在或权限不足"
        );

        search();

        return;
    }

    QString amount = QString::fromStdString(
        result.output
    ).trimmed();

    QMessageBox::information(
        this,
        "购买成功",
        QString("成功购买 %1 本图书。\n实际成交金额：%2")
            .arg(quantityBox->value())
            .arg(amount)
    );

    search();
}
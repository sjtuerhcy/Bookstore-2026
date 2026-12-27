#pragma once
#include <QWidget>
#include <QString>
#include <QStringList>
#include <string>

class BookstoreAdapter;
class QComboBox;
class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;

class BookPage : public QWidget {
public:
    enum class Mode { Query, Purchase, Manage, Inventory };
    explicit BookPage(BookstoreAdapter &adapter, Mode mode, QWidget *parent = nullptr);
    void refresh();
private:
    BookstoreAdapter &adapter_;
    Mode mode_;
    QComboBox *filter_;
    QLineEdit *search_;
    QTableWidget *table_;
    QLabel *status_;
    QLabel *selected_;
    QPushButton *rowAction_ = nullptr;
    QPushButton *editAction_ = nullptr;
    void load();
    void updateActions();
    void selectOrCreate();
    void selectRow();
    void editSelected();
    void importSelected();
    void buySelected();
    QStringList currentRow() const;
    QStringList selectedRecord();
};

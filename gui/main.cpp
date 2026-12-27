
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // 创建主窗口
    QMainWindow window;
    window.setWindowTitle("Bookstore");
    window.resize(800, 600);

    // 创建中央控件和垂直布局
    QWidget *central = new QWidget(&window);
    QVBoxLayout *layout = new QVBoxLayout(central);

    // 创建标题
    QLabel *title = new QLabel("Welcome to Bookstore");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 28px;");

    // 创建按钮
    QPushButton *button = new QPushButton("进入系统");
    button->setMinimumHeight(40);

    // 将控件添加到布局
    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(button);
    layout->addStretch();

    // 连接按钮的点击信号
    QObject::connect(
        button, &QPushButton::clicked,
        &window, [&window]() {
            QMessageBox::information(
                &window,
                "Bookstore",
                "GUI 启动成功！"
            );
        }
    );

    window.setCentralWidget(central);
    window.show();

    return app.exec();
}
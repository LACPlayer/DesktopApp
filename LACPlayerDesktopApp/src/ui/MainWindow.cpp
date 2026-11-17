#include "MainWindow.hpp"

#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("LACPlayer");
    resize(1280, 720);

    QLabel *label = new QLabel("Hello World!", this);

    label->setAlignment(Qt::AlignCenter);

    setCentralWidget(label);
}

#include "MainWindow.h"

#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // Window configuration
    setWindowTitle("Aurora Media Center");
    resize(1280, 720);

    // Create Hello World label
    QLabel *label = new QLabel("Hello World!", this);

    // Center the text
    label->setAlignment(Qt::AlignCenter);

    // Set label as central widget
    setCentralWidget(label);
}
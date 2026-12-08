#include "serialportapp.h"
#include <QApplication>
#include "QIcon"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    SerialPortApp w;
    w.setWindowIcon(QIcon("UART.ico")); //窗口左上角图标
    w.show();

    return a.exec();
}

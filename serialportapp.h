#ifndef SERIALPORTAPP_H
#define SERIALPORTAPP_H

#include <QWidget>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QFile>
#include <QTimer>           //日期时间类:用于添加时间戳

namespace Ui {
class SerialPortApp;
}

class SerialPortApp : public QWidget
{
    Q_OBJECT

public:
    explicit SerialPortApp(QWidget *parent = nullptr);
    ~SerialPortApp();

    void timerEvent(QTimerEvent *event);
private slots:
    void on_openBt_clicked();

    void on_sendBt_clicked();

    void on_autoCheckBox_clicked(bool checked);

    void on_clearSendSizeBt_clicked();

    void on_sendHexCb_clicked(bool checked);

    void on_recvHexCb_clicked(bool checked);

    void on_clearRecvSizeBt_clicked();

    void on_selectfileBt_clicked();

    void on_sendfileBt_clicked();

    void send_file_text(quint64 size);

    void on_btnSerialCheck_clicked();

    //初始化相关
    void refreshSeriaPorts();           //刷新串口列表 （动态检测虚拟串口
    void displayPortInfo(const QSerialPortInfo &info);  //在控制台显示串口详细信息
    QString getAllPortName();              //获取所有串口名称

    //串口数据接收
    void serialPortReadyRead();         //串口有数据可读
    //自动发送相关
    void autoSendData();                // 定时器触发自动发送
    //void onchkTimSend_stateChanged(int state);  // 是否自动发送
private:
    Ui::SerialPortApp *ui;
    int timerid;
    qint32 sendsize;
    qint32 recvsize;
    QFile file;//发送文件
    qint32 sendfilesize;

    QSerialPort *serialPort;
    QTimer *sendTimer;

    // 初始化函数
    void loadPortConfig();      // 加载串口配置选项
    void connectSignalsSlots(); // 连接信号和槽
};

#endif // SERIALPORTAPP_H

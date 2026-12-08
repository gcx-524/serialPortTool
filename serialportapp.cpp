#include "serialportapp.h"
#include "ui_serialportapp.h"
#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>
#include <QSerialPortInfo>  //在打开串口之前，先了解系统中有哪些串口设备可用，以及这些设备的详细信息
#include <QSerialPort>
 #include <QDebug>
#include <QDateTime>

SerialPortApp::SerialPortApp(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::SerialPortApp)
{
    ui->setupUi(this);

    //step1: QSerialPort创建串口对象
    // - 功能: 打开/关闭串口、读写数据、配置参数
    serialPort = new QSerialPort(this);

    //step2: QTimer创建QT定时器
    // - 功能: 每隔一段时间触发一次信号

    sendTimer = new QTimer(this);


    // step3: 加载串口配置选项
    // 作用: 填充下拉框（波特率、数据位、停止位、校验位）
    loadPortConfig();

    // step4: 连接信号和槽
    // 作用: 将按钮点击、串口数据到达等事件绑定到处理函数
    connectSignalsSlots();

    //初始化接收，发送字节数记录
    recvsize = sendsize = 0;
}

SerialPortApp::~SerialPortApp()
{
    delete ui;
}

//功能: 加载串口配置选项到下拉框
void SerialPortApp::loadPortConfig()
{
    //波特率选项
    ui->rateCb->addItem("1200",QSerialPort::Baud1200);
    ui->rateCb->addItem("2400", QSerialPort::Baud2400);
    ui->rateCb->addItem("4800", QSerialPort::Baud4800);
    ui->rateCb->addItem("9600", QSerialPort::Baud9600);
    ui->rateCb->addItem("19200", QSerialPort::Baud19200);
    ui->rateCb->addItem("38400", QSerialPort::Baud38400);
    ui->rateCb->addItem("57600", QSerialPort::Baud57600);
    ui->rateCb->addItem("115200", QSerialPort::Baud115200);
    ui->rateCb->setCurrentText("9600");

    //数据位
    ui->dataCb->addItem("5",QSerialPort::Data5);
    ui->dataCb->addItem("6", QSerialPort::Data6);
    ui->dataCb->addItem("7", QSerialPort::Data7);
    ui->dataCb->addItem("8", QSerialPort::Data8);
    ui->dataCb->setCurrentText("8");

    //停止位
    ui->stopCb->addItem("1",QSerialPort::QSerialPort::OneStop);
    ui->stopCb->addItem("1.5",QSerialPort::OneAndHalfStop);
    ui->stopCb->addItem("2",QSerialPort::QSerialPort::TwoStop);
    ui->stopCb->setCurrentText("1");

    //校验位
    ui->priCb->addItem("None",QSerialPort::NoParity);
    ui->priCb->addItem("Even", QSerialPort::EvenParity);
    ui->priCb->addItem("Odd", QSerialPort::OddParity);
    ui->priCb->addItem("Space", QSerialPort::SpaceParity);
    ui->priCb->addItem("Mark", QSerialPort::MarkParity);
    ui->priCb->setCurrentText("None");
}

void SerialPortApp::connectSignalsSlots()
{
    //串口数据接收
    //serialPort 串口对象
    //当设备（这里是串口）有新数据可以读取时，Qt 内部会自动触发信号 QIODevice::readyRead()
    //serialPortReadyRead,将数据显示在界面
    connect(serialPort,&QSerialPort::readyRead,this,&SerialPortApp::serialPortReadyRead);

    //自动发送定时器
    connect(sendTimer,&QTimer::timeout,this,&SerialPortApp::autoSendData);

    // 添加错误监控
    connect(serialPort, &QSerialPort::errorOccurred, this, [=](QSerialPort::SerialPortError error){
        qDebug() << "!!!!! 串口错误发生 !!!!!";
        qDebug() << "错误代码:" << error;
        qDebug() << "错误信息:" << serialPort->errorString();
        qDebug() << "isOpen():" << serialPort->isOpen();

        if(error != QSerialPort::NoError && error != QSerialPort::TimeoutError) {
            // 打印调用堆栈（如果可能）
            qDebug() << "发生严重错误，串口可能被关闭";
        }
    });

    // 监控串口关闭
    connect(serialPort, &QSerialPort::aboutToClose, this, [=](){
        qDebug() << "!!!!! 串口即将关闭 !!!!!";
        qDebug() << "当前调用位置: aboutToClose 信号";
    });
}

//打开/关闭串口
void SerialPortApp::on_openBt_clicked()
{
    qDebug() << 1;

    //当前串口：打开状态
    if(serialPort->isOpen())
    {
        qDebug() << 2;

        serialPort->close();
        //1.恢复开关文字状态
        ui->openBt->setText("打开串口");

        //恢复调节串口属性控件：可用状态
        //当串口打开时，用户不能再去改配置，比如波特率、校验位等参数
        //否则，当前串口通信参数会失效，串口通信会错乱
        //所以在打开时锁定修改（setEnabled(false)）
        //当前关闭开关，解锁串口属性设定
        ui->comCb->setEnabled(true);           //端口
        ui->rateCb->setEnabled(true);          //波特率
        ui->dataCb->setEnabled(true);          //数据位
        ui->stopCb->setEnabled(true);          //停止位
        ui->priCb->setEnabled(true);           //校验位
        ui->btnSerialCheck->setEnabled(true);  //串口检测
        QMessageBox::information(this,"Prompt","串口已关闭");
        return;
    }

    //没有正在打开的串口
    else
    {
        qDebug() << 3;

        //检测是否选择了串口
        if(ui->comCb->currentText().isEmpty())
        {
            QMessageBox::warning(this,"Warning","请先检测串口+选择串口");
            return;
        }

        //配置串口
        //1.获取当前串口名称,程序通过“串口名字”识别串口
        serialPort->setPortName(ui->comCb->currentText());

        //2.currentData()读取波特率，setBaudRate()设置波特率
        //currentData()得到的是QVariant，需要toInt()解开QVariant中的数据
        serialPort->setBaudRate(ui->rateCb->currentData().toInt());

        //3.设置数据位
        //void QSerialPort::setDataBits(QSerialPort::DataBits dataBits); 函数参数只接受“枚举变量”
        //static_cast<QSerialPort::DataBits> 强制类型转化：QSerialPort类的DateBits枚举的变量
        serialPort->setDataBits(static_cast<QSerialPort::DataBits>(ui->dataCb->currentData().toInt()));

        //4.设置停止位
        serialPort->setStopBits(static_cast<QSerialPort::StopBits>(ui->stopCb->currentData().toInt()));

        //5.设置校验位
        serialPort->setParity(static_cast<QSerialPort::Parity>(ui->priCb->currentData().toInt()));

        //成功打开串口
        //QIODevice：Qt 所有输入/输出设备的基类
        //QIODevice::open()：open() 是从 QIODevice 类继承来的函数,QSerialPort是QIODevice
        //QIODevice::OpenMode 是一个枚举类型，定义了打开设备时的读写方式,ReadWrite(可读可写)
        if(serialPort->open(QIODevice::ReadWrite))
        {
            ui->openBt->setText("关闭串口");
            //打开串口，锁定串口属性不可修改
            ui->comCb->setEnabled(false);           //端口
            ui->rateCb->setEnabled(false);          //波特率
            ui->dataCb->setEnabled(false);          //数据位
            ui->stopCb->setEnabled(false);          //停止位
            ui->priCb->setEnabled(false);           //校验位
            ui->btnSerialCheck->setEnabled(false);  //串口检测

            QMessageBox::information(this, "提示",
                        QString("串口打开成功！\n\n"
                                "端口: %1\n"
                                "波特率: %2\n"
                                "数据位: %3\n"
                                "停止位: %4\n"
                                "校验位: %5")
                        .arg(ui->comCb->currentText())
                        .arg(ui->rateCb->currentText())
                        .arg(ui->dataCb->currentText())
                        .arg(ui->stopCb->currentText())
                        .arg(ui->priCb->currentText()));

        }
        //打开串口失败
        else {
                    QMessageBox::critical(this, "错误",
                        QString("串口打开失败！\n\n"
                                "错误信息: %1\n\n"
                                "可能原因:\n"
                                "1. 串口已被其他程序占用\n"
                                "2. 虚拟串口驱动未正确安装\n"
                                "3. 权限不足（Linux系统）")
                        .arg(serialPort->errorString()));
             }
       }
}

//发送串口数据函数
void SerialPortApp::on_sendBt_clicked()
{
    if(!serialPort->isOpen())
    {
        QMessageBox::warning(this,"Warning","请先打开串口");
        return;
    }
    //toPlainText() 不带样式纯文本
    QString time_text = ui->sendText->toPlainText();
    if(time_text.isEmpty()) {
        QMessageBox::warning(this, "警告", "发送内容不能为空！");
        return;
    }

    //Hex发送模式:转换当前时间戳文本为Hex模式

    QByteArray data;
    if(ui->chk_send_hex->isChecked())
    {
        time_text.replace(" ","");      //先替换所有空格

        //fromHex:将字符视为十六进制数字（两个字符=一个字节）
        //toLocal8Bit()：将输入框文本->字节序列
        //比如 "414243" → 字节 '4' '1' '4' '2' '4' '3'
        data = QByteArray::fromHex(time_text.toLocal8Bit());
    }
    else
    {
        data = time_text.toLocal8Bit();
        if(ui->chk_send_line->isChecked())
        {
            data.append("\r\n");
        }
    }

    //发送数据
    //1.将QByteAerray data 中存储数据，写入串口缓冲区
    //qint64 字节数
    //QSerialPort::write
    qint64 ret = serialPort->write(data);
    sendsize+=ret; //累计发送的字节数
    if(ret == -1) {
        QMessageBox::critical(this, "错误", "数据发送失败！");
    }
    else {
        qDebug() << "发送" << ret << "字节数据";
    }
    //ui->sendText->clear();

    //设置显示
    ui->sendsizelabel->setText(QString::number(sendsize));
}

void SerialPortApp::on_autoCheckBox_clicked(bool checked)
{
    if(checked)
    {
        //获取定时发送周期
        int ms = ui->autotimeEdit->text().toInt();
        if(ms < 2)
        {
            QMessageBox::warning(this, "时间提示","设置时间必须大于100ms");
            ui->autoCheckBox->setChecked(false);
            return;
        }
        //启动定时器事件
        timerid = this->startTimer(ms);
    }else {
        //关闭定时器事件
        this->killTimer(timerid);
    }
}

//void SerialPortApp::onchkTimSend_stateChanged(int state)
//{
//    if(state == Qt::Checked) {
//        int interval = ui->autotimeEdit->value();
//        sendTimer->start(interval);
//        qDebug() << "启动自动发送，间隔:" << interval << "ms";
//    }
//    else {
//        sendTimer->stop();
//        qDebug() << "停止自动发送";
//    }
//}

void SerialPortApp::autoSendData()
{
    on_sendBt_clicked();
}

void SerialPortApp::timerEvent(QTimerEvent *event)
{
    on_sendBt_clicked();
}


void SerialPortApp::on_clearSendSizeBt_clicked()
{
    //清空发送的字节数
    sendsize=0;
    ui->sendsizelabel->setText("0");  //清空发送字节数
    ui->sendText->clear();            //清空发送区域文本
}


//十六进制和十进制转换--发送
void SerialPortApp::on_sendHexCb_clicked(bool checked)
{
    if(checked)//十进制转十六进制
    {
        QString data = ui->sendText->toPlainText();
        QByteArray array = data.toUtf8().toHex();
        ui->sendText->setText(QString(array));
    }else//六十进制转十进制
    {
        QString data = ui->sendText->toPlainText();
        QByteArray array;
        if(data.size()%2 != 0)data.insert(0,'0');
        for(int i=0; i<data.size()/2; i++)
        {
            QString t = data.mid(2*i, 2);
            bool ok=false;
            int ihex = t.toInt(&ok, 16);
            array.append(ihex);
        }
        ui->sendText->setText(QString(array));
    }
}


//十六进制和十进制转换 --接收
void SerialPortApp::on_recvHexCb_clicked(bool checked)
{
    if(checked)//十进制转十六进制
    {
        QString data = ui->recvText->toPlainText();
        QByteArray array = data.toUtf8().toHex();
        //ui->recvText->setText(QString(array));
        ui->recvText->setPlainText(QString(array));
    }else//六十进制转十进制
    {
        QString data = ui->recvText->toPlainText();
        QByteArray array;
        if(data.size()%2 != 0)data.insert(0,'0');
        for(int i=0; i<data.size()/2; i++)
        {
            QString t = data.mid(2*i, 2);
            bool ok=false;
            int ihex = t.toInt(&ok, 16);
            array.append(ihex);
        }
        //ui->recvText->setText(QString(array));
        ui->recvText->setPlainText(QString(array));
    }
}

//接收串口数据函数
void SerialPortApp::serialPortReadyRead()
{
    //1.存储读取出的数据
    //串口以“字节”为单位发送数据，QT接收+存储到缓冲区中
    //serialPort串口调用readAll()函数，将缓冲区的所有数据都读取出来
    //QByteArray接收一整段“串口数据（由Byte组成）”+清空缓冲区
    QByteArray data = serialPort->readAll();
    recvsize += data.size();

    //2.判断是否读取到数据
    if(data.isEmpty()) return;


    //3.记录串口数据传入的时间戳功能
    QString time_text;       //存储时间戳
    if(ui->chk_rev_time->isChecked())
    {
        time_text += "[" + QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") + "]";
    }

    //4.Hex接收模式(将“二进制”文本->“十六进制”文本)
    //toUpper()大写
    //接收依旧以“二进制”，显示以“十六进制”
    if(ui->chk_rev_hex->isChecked())
    {
        time_text += data.toHex(' ').toUpper();
    }
    else
    {
        //按照普通文本显示
        time_text = QString::fromLocal8Bit(data);
    }

    //5.自动换行功能
    if(ui->chk_rev_line->isChecked())
    {
        ui->recvText->appendPlainText(time_text);        //新数据追加到下一行

    }
    else
    {
        ui->recvText->insertPlainText(time_text);         //数据全部堆在一行
    }

    //设置显示
    ui->recvsizelabel->setText(QString::number(recvsize));
}

void SerialPortApp::on_clearRecvSizeBt_clicked()
{
    recvsize = 0;
    ui->recvText->clear();
    ui->recvsizelabel->setText("0");
}

//选择要发送的文件
void SerialPortApp::on_selectfileBt_clicked()
{
    QString path  = QFileDialog::getOpenFileName(this);
    ui->filepathEdit->setText(path);
}

void SerialPortApp::on_sendfileBt_clicked()
{
    if (!serialPort->isOpen())
    {
        QMessageBox::warning(this, "Warning", "请先打开串口！");
        return;
    }
    QString filePath = ui->filepathEdit->text();
    file.setFileName(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::critical(this, "错误", "文件打开失败！");
        return;
    }
    qint64 totalSize = file.size();
    ui->progressBar->setMaximum(totalSize);
    ui->progressBar->setValue(0);
    sendfilesize = 0;

    // 先断开旧的，防止重复绑定
    disconnect(serialPort, &QSerialPort::bytesWritten, this, &SerialPortApp::send_file_text);
    connect(serialPort, &QSerialPort::bytesWritten, this, &SerialPortApp::send_file_text);

    // 先发第一块
    QByteArray array = file.read(128);
    if (!array.isEmpty())
    {
        qint64 w = serialPort->write(array);
        sendfilesize += w;
        ui->progressBar->setValue(sendfilesize);
    }
    else
    {
        file.close();
        disconnect(serialPort, &QSerialPort::bytesWritten, this, &SerialPortApp::send_file_text);
    }
}

void SerialPortApp::send_file_text(quint64 size)
{
    QByteArray array = file.read(128);
    if (array.isEmpty())
    {
        // 文件读完
        file.close();
        disconnect(serialPort, &QSerialPort::bytesWritten, this, &SerialPortApp::send_file_text);
        QMessageBox::information(this, "提示", "文件发送完成");
        return;
    }
    qint64 w = serialPort->write(array);
    sendfilesize += w;
    ui->progressBar->setValue(sendfilesize);
}


//读取 组合框 comCb串口列表 里当前的选项（串口）名字
QString SerialPortApp::getAllPortName()
{

    QString names;
    for(int i = 0; i < ui->comCb->count(); i++)
    {
        names += ui->comCb->itemText(i) + "\n";
    }
    return names;
}

void SerialPortApp::displayPortInfo(const QSerialPortInfo &info)
{
    qDebug() << "========== 串口信息 ==========";
    qDebug() << "端口名称:" << info.portName();           // COM3, ttyUSB0
    qDebug() << "描述:" << info.description();           // 串口描述
    qDebug() << "制造商:" << info.manufacturer();        // 制造商名称
    qDebug() << "系统位置:" << info.systemLocation();    // 系统路径
    // 判断是否为虚拟串口
    // 虚拟串口通常描述中包含 "Virtual" 或制造商为空
    if(info.description().contains("Virtual", Qt::CaseInsensitive) ||
       info.manufacturer().isEmpty()) {
        qDebug() << "类型: 虚拟串口";
    }
    qDebug() << "==============================";
}

void SerialPortApp::refreshSeriaPorts()
{
    //1.清空当前列表
    ui->comCb->clear();
    //2.获取所有可用串口
    //QSerialPortInfo::availablePorts() 会自动检测，但是无论是否有串口都会返回QList列表
    QList<QSerialPortInfo> portList = QSerialPortInfo::availablePorts();
    //3.检查列表中是否有可用串口
    if(portList.isEmpty())
    {
        qDebug()<<"未检测到可用串口";
        return;
    }
    //4.遍历所有串口+添加到下拉框
    foreach(const QSerialPortInfo &info, portList)
    {
        //foreach遍历portList串口列表
        //通过QSerialPortInfo获取当前串口信息
        //portName()获取串口名字
        ui->comCb->addItem(info.portName());
        displayPortInfo(info);
    }
    //QList中count()获取列表元素数量
    qDebug()<<"检测到："<<portList.count();
}

//检测串口按钮点击事件
void SerialPortApp::on_btnSerialCheck_clicked()
{
    //1.刷新串口列表
    refreshSeriaPorts();

    //2.检测是否有可用串口
    if(ui->comCb->count() == 0)
    {
        QMessageBox::warning(this,"Warning","提示：\n"
                                            "1. 请检查是否安装了虚拟串口驱动\n"
                                            "2. 虚拟串口软件是否已创建端口\n");
        return;
    }
    //3.显示检测结果
    //getAllPortName() 自定义：获取所有串口名称
    QMessageBox::information(this,"Prompt", QString("检测到 %1 个串口\n\n"
                                                   "当前串口列表:\n%2")
                             .arg(ui->comCb->count())
                             .arg(getAllPortName())
                             );
}

#include <QDebug>
#include <QVector>
#include <errno.h>
#include "modbustcpclient.h"

ModbusTcpClient::ModbusTcpClient(QObject *parent): QObject{parent}{

}

bool ModbusTcpClient::connectDevice(const QString &ip, int port,int unitid)
{
    if (m_isConnected) {
        qWarning() << "设备已经处于连接状态！";
        return true;
    }

    mb = modbus_new_tcp(ip.toUtf8().constData(), port);
    if(mb == nullptr){
        QString err = "无法创建 libmodbus 句柄，内存不足！";
        qCritical() << err;
        emit disconnected_error(err);
        return false;
    }

    //modbus_set_debug(mb, TRUE);   //开启modbus调试

    modbus_set_slave(mb, unitid);

    // 必须设置超时，否则默认值为 0 导致 select 立即返回，连接失败
    modbus_set_response_timeout(mb, 0, 3000000);

    qInfo() << QString("正在尝试连接 Modbus 设备 [%1:%2]...").arg(ip).arg(port);

    if (modbus_connect(mb) == -1) {
        // modbus_strerror(errno) 会自动把系统底层的错误码翻译成人话（比如 "Connection refused"）
        QString err = QString("Modbus 连接失败: %1").arg(modbus_strerror(errno));
        qCritical() << err;

        modbus_free(mb); // 释放内存，防止内存泄漏
        mb = nullptr;
        emit disconnected_error(err); // 失败
        return false;
    }

    m_isConnected = true; // 做好标记，防止下次重复连接
    qInfo() << "Modbus 设备连接成功！";

    emit connected(); // 发射信号！AppManager 听到这个信号就会在控制台打印

    return true;
}

void ModbusTcpClient::disconnectDevice()
{
    // 1. 检查是否存在有效的底层通讯句柄
    if (mb != nullptr) {
        // 挂断物理层的 TCP 连接
        modbus_close(mb);

        // 释放 modbus_new_tcp 申请的内存空间
        modbus_free(mb);

        // 将指针置空，防止后续代码误用“野指针”导致程序崩溃
        mb = nullptr;
    }

    // 2. 更新状态并向上层汇报
    if (m_isConnected) {
        m_isConnected = false;
        qInfo() << "Modbus 设备已主动断开连接。";

        // 发射信号，通知 AppManager 和 QML 界面“设备已断开”
        emit disconnected_error("Modbus 设备已主动断开连接。");
    }
}

void ModbusTcpClient::readRegisters(int startAddress, int count)
{
    if(!mb) return;
    if(count <= 0 || count >= 125){
        emit readError(startAddress,"读取数据数量不合法!");
        return;
    }

    QVector<uint16_t> dest(count);

    int ret = modbus_read_registers(mb,startAddress,count,dest.data());   //读取保持寄存器
    //qDebug()<<startAddress<<count;
    if(ret == -1){
        QString err = QString("数据读取失败: %1").arg(modbus_strerror(errno));

        if (isFatalNetworkError()) {
            // 连接死了，清理现场，通知上层启动重连
            modbus_close(mb);
            modbus_free(mb);
            mb = nullptr;
            m_isConnected = false;
            emit disconnected_error(err);
        } else {
            // 超时等暂时性问题，维持原逻辑
            m_consecutiveFailures++;
            if(m_consecutiveFailures >= MAX_FAILURES){
                modbus_close(mb);
                modbus_free(mb);
                mb = nullptr;
                m_isConnected = false;
                m_consecutiveFailures = 0;
                emit disconnected_error(QString("连续 %1 次读取失败，判定连接已断").arg(MAX_FAILURES));
            }
            emit readError(startAddress, err);
        }
        return;
    }
    m_consecutiveFailures = 0;
    emit dataReceived(startAddress, dest);
}

void ModbusTcpClient::writeRegisters(int startAddress, int value)
{
    if(!mb) return;
    if(startAddress < 0 || value < 0) return;

    qDebug()<<"modbus发送数据接收到数据["<<value<<"]";

    int ret = modbus_write_register(mb,startAddress,value);
    if(ret == -1){
        QString err = QString("数据写入失败: %1").arg(modbus_strerror(errno));
        if (isFatalNetworkError()) {
            modbus_close(mb);
            modbus_free(mb);
            mb = nullptr;
            m_isConnected = false;
            m_consecutiveFailures = 0;
            emit disconnected_error(err);
        } else {
            m_consecutiveFailures++;
            if(m_consecutiveFailures >= MAX_FAILURES){
                modbus_close(mb);
                modbus_free(mb);
                mb = nullptr;
                m_isConnected = false;
                m_consecutiveFailures = 0;
                emit disconnected_error(QString("连续 %1 次写入失败，判定连接已断").arg(MAX_FAILURES));
            }
            emit readError(startAddress, err);
        }
        return;
    }
    m_consecutiveFailures = 0;
    emit writeSucceed(startAddress, value);
}

bool ModbusTcpClient::isFatalNetworkError() const
{
    return errno == ECONNRESET
           || errno == ECONNABORTED
           || errno == ENOTCONN
           || errno == EPIPE
           || errno == EBADF;
}

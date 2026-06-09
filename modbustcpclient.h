#ifndef MODBUSTCPCLIENT_H
#define MODBUSTCPCLIENT_H
#include <QObject>
#include "modbus.h"

static constexpr int MAX_FAILURES = 3;  // 数据获取失败最大次数

class ModbusTcpClient : public QObject
{
    Q_OBJECT
public:
    explicit ModbusTcpClient(QObject *parent = nullptr);


private:
    modbus_t* mb{nullptr};  //modbus
    bool m_isConnected{false};
    bool isFatalNetworkError() const;
    int m_consecutiveFailures{0};               //数据获取连续失败次数

public slots:
    bool connectDevice(const QString &ip, int port,int unitid); //连接modbus
    void disconnectDevice();    //断开连接

    void readRegisters(int startAddress, int count);    //读取数据
    void writeRegisters(int startAddress, int value);   //写数据

signals:
    void connected();             //连接成功
    void disconnected_error(const QString &err);    //断开连接/异常
    void readError(int startAddress, const QString &errorMsg);  //读取数据报错
    void writeSucceed(int startAddress, int value);  //写数据成功
    void dataReceived(int startAddress,const QVector<uint16_t> data);   //获取数据
};

#endif // MODBUSTCPCLIENT_H

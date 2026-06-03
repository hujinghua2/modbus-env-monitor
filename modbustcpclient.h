#ifndef MODBUSTCPCLIENT_H
#define MODBUSTCPCLIENT_H
#include <QObject>
#include "modbus.h"

class ModbusTcpClient : public QObject
{
    Q_OBJECT
public:
    explicit ModbusTcpClient(QObject *parent = nullptr);

    Q_INVOKABLE bool connectDevice(const QString &ip, int port);
    Q_INVOKABLE void disconnectDevice();

    void readRegisters(int startAddress, int count);    //读取数据
    void writeRegisters(int startAddress, int value);   //写数据
private:
    modbus_t* mb{nullptr};  //modbus
    bool m_isConnected{false};
signals:
    void connected();       //连接成功
    void disconnected();    //断开连接
    void errorOccurred(const QString &errorMsg);    //全局报错
    void readError(int startAddress, const QString &errorMsg);  //读取数据报错
    void writeSucceed(int startAddress, int vlaue);  //写数据成功
    void dataReceived(int startAddress,QVector<uint16_t> &data);   //获取数据
};

#endif // MODBUSTCPCLIENT_H

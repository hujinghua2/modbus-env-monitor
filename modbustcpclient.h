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
private:
    modbus_t* mb{nullptr};  //modbus
    bool m_isConnected{false};
signals:
    void connected();       //连接成功
    void disconnected();    //断开连接
    void errorOccurred(const QString &errorMsg);    //报错
    void dataReceived(int startAddress,QVector<uint16_t> &data);   //数据
};

#endif // MODBUSTCPCLIENT_H

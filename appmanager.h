#ifndef APPMANAGER_H
#define APPMANAGER_H

#include <QObject>
#include <QHash>
#include <QQueue>
#include <QThread>
#include "modbustcpclient.h"
#include "config.h"

class AppManager : public QObject
{
    Q_OBJECT

public:
    explicit AppManager(QObject *parent = nullptr);
    ~AppManager();

    void init();
    void initConfig(const QString& overrideIp,int overridePort);
public:

    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY temperatureChanged FINAL)
    Q_PROPERTY(double humidity READ humidity WRITE setHumidity NOTIFY humidityChanged FINAL)
    Q_PROPERTY(double illumination READ illumination WRITE setIllumination NOTIFY illuminationChanged FINAL)
    Q_PROPERTY(double soilhumidity READ soilhumidity WRITE setSoilhumidity NOTIFY soilhumidityChanged FINAL)
    Q_PROPERTY(double gas READ gas WRITE setGas NOTIFY gasChanged FINAL)
    Q_PROPERTY(double raindrop READ raindrop WRITE setRaindrop NOTIFY raindropChanged FINAL)
    Q_PROPERTY(int progressbar READ progressbar WRITE setProgressbar NOTIFY progressbarChanged FINAL)

public:
    double temperature() const { return m_temperature; }
    double humidity() const { return m_humidity; }
    double illumination() const { return m_illumination; }
    double soilhumidity() const { return m_soilhumidity; }
    double gas() const { return m_gas; }
    double raindrop() const { return m_raindrop; }
    int progressbar() const { return m_progressbar; }

    void setTemperature(double value);
    void setHumidity(double value);
    void setIllumination(double value);
    void setSoilhumidity(double value);
    void setGas(double value);
    void setRaindrop(double value);
    void setProgressbar(int value);

    void writeValueByName(const QString& name, double uiValue);     //根据名字找到起始地址并且添加到写入数据队列

private:
    double m_temperature{0.0};  // 温度
    double m_humidity{0.0};      // 湿度
    double m_illumination{0.0}; // 光照
    double m_soilhumidity{0.0}; // 土壤湿度
    double m_gas{0.0};          // 有害气体
    double m_raindrop{0.0};     // 雨滴
    int m_progressbar{0};       // 进度条

private:
    ModbusTcpClient *m_modbus {nullptr};        //modbus上下文
    QTimer *pollingTimer{nullptr};              //定时器
    aquasys::Config m_config;                   //配置数据
    QHash<int,qint64> m_nextReadTimes;          //记录上一次读取的时间
    QSet<int> m_busyAddresses;                  //记录正在等待响应的传感器地址,自动跳过还在等待响应的传感器,避免重复读取
    QQueue<aquasys::WriteTask> m_writeQueue;    //下发光照控制队列
    QThread *m_thread{nullptr};                  //线程

signals:
    void temperatureChanged(double value);
    void humidityChanged(double value);
    void illuminationChanged(double value);
    void soilhumidityChanged(double value);
    void gasChanged(double value);
    void raindropChanged(double value);
    void progressbarChanged(int value);

signals:

    void threadConnectDevice(const QString &ip, int port,int unitid);   //连接modbus
    void threadReadRegisters(int addr,int length);                      //读取数据
    void threadWriteRegisters(int addr,int vlaude);                     //写入数据
    void threadDisconnectDevice();                                      //断开连接
};

#endif // APPMANAGER_H

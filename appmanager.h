#ifndef APPMANAGER_H
#define APPMANAGER_H

#include <QObject>
#include <QHash>
#include <QQueue>
#include <QThread>
#include <QVector>
#include <QFileSystemWatcher>
#include "modbustcpclient.h"
#include "config.h"
#include "databasemanager.h"
#include "sensorhandler.h"

#define NEXT_PICTURE_TIME 3000

//看门狗部分
static constexpr int WATCHDOG_INTERVAL = 10000;  // 每 10 秒检查
static constexpr int WATCHDOG_TIMEOUT  = 30000;  // 30 秒无数据判死

class AppManager : public QObject
{
    Q_OBJECT

public:
    explicit AppManager(QObject *parent = nullptr);
    ~AppManager();

    void init();
    void binding_Signals();     //绑定信号
    void dispose_Signals();     //处理信号
    void initConfig(const QString& overrideIp,int overridePort);
public:
    //界面数据
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY temperatureChanged FINAL)
    Q_PROPERTY(double humidity READ humidity WRITE setHumidity NOTIFY humidityChanged FINAL)
    Q_PROPERTY(double illumination READ illumination WRITE setIllumination NOTIFY illuminationChanged FINAL)
    Q_PROPERTY(double soilhumidity READ soilhumidity WRITE setSoilhumidity NOTIFY soilhumidityChanged FINAL)
    Q_PROPERTY(double gas READ gas WRITE setGas NOTIFY gasChanged FINAL)
    Q_PROPERTY(double raindrop READ raindrop WRITE setRaindrop NOTIFY raindropChanged FINAL)
    Q_PROPERTY(int progressbar READ progressbar WRITE setProgressbar NOTIFY progressbarChanged FINAL)

    //界面热重载
    Q_PROPERTY(QString ipAddress READ ipAddress NOTIFY ipAddressChanged FINAL)
    Q_PROPERTY(int port READ port NOTIFY portChanged FINAL)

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

    //界面热重载
    Q_INVOKABLE void reconnectWithParams(const QString &ip, int port);  // QML 调用的入口
    QString ipAddress() const { return m_ipAddress; }
    int port() const { return m_port; }
    bool isConnected() const { return m_isConnected; }

    // 连接状态（界面热重载需要）
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY isConnectedChanged FINAL)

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
    QHash<int,qint64> m_nextReadTimes;          //记录下一次读取的时间
    QSet<int> m_busyAddresses;                  //记录正在等待响应的传感器地址,自动跳过还在等待响应的传感器,避免重复读取
    QQueue<aquasys::WriteTask> m_writeQueue;    //下发光照控制队列
    QThread *m_thread_modbus{nullptr};          //modbus线程
    DatabaseManager *m_sql{nullptr};            //sql
    QThread *m_thread_sql{nullptr};             //sql线程
    QHash<QString, qint64> m_nextChartPushTime; //每个传感器下次推图的时间
    QTimer *reconnectTimer{nullptr};             //重连定时器
    int m_reconnectInterval{2000};              //重连间隔

    //看门狗
    QTimer *watchdogTimer{nullptr};
    qint64 m_lastSuccessTime{0};

    //多态
    QVector<sensorhandler*> m_handlers;

    //热重载
    QFileSystemWatcher *m_configWatcher{nullptr};

    QString m_ipAddress;
    int m_port{502};
    bool m_isConnected{false};

signals:
    //QML界面信号
    void temperatureChanged(double value);
    void humidityChanged(double value);
    void illuminationChanged(double value);
    void soilhumidityChanged(double value);
    void gasChanged(double value);
    void raindropChanged(double value);
    void progressbarChanged(int value);

    void chartPointReady(const QString& name, double value, qint64 timestamp);  //折线图数据推送信号

    //界面热重载
    void ipAddressChanged();
    void portChanged();
    void isConnectedChanged();
signals:
    //modbus信号
    void threadConnectDevice(const QString &ip, int port,int unitid);   //连接modbus
    void threadReadRegisters(int addr,int length);                      //读取数据
    void threadWriteRegisters(int addr,int value);                     //写入数据
    void threadDisconnectDevice();                                      //断开连接

signals:
    //Sql信号
    void threadConnectSql(const QString &path);
    void threadSendData(const QString& name, double value, qint64 timestamp);
};

#endif // APPMANAGER_H

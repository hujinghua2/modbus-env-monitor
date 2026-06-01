#include <QDebug>
#include <QtMath>
#include <QQmlContext>
#include <QTimer>
#include <QStandardPaths>
#include <QDir>
#include "appmanager.h"


AppManager::AppManager(QObject *parent): QObject{parent}
{
    m_modbus = new ModbusTcpClient(this);
    pollingTimer = new QTimer(this);
    pollingTimer->setInterval(500); //待修改为时间轮询调度器

    init();
}

void AppManager::init()
{
    //监听连接
    connect(m_modbus, &ModbusTcpClient::connected, this, [this](){
        qInfo() << "底层通讯已成功连上 Modbus 设备！";
        pollingTimer->start();
    });

    // 监听断开连接
    connect(m_modbus, &ModbusTcpClient::disconnected, this, [this](){
        qWarning() << "注意，底层 Modbus 设备已断开！";
        pollingTimer->stop();
    });

    // 监听底层抛出的任何报错（比如网络不通、句柄创建失败）
    connect(m_modbus, &ModbusTcpClient::errorOccurred, this, [](const QString &err){
        qCritical() << "通讯兵遭遇错误 ->" << err;
        //后续出错,做特殊处理
    });

    //读取数据
    connect(pollingTimer,&QTimer::timeout,this,[this](){
         qInfo() << "开始读取数据";
        m_modbus->readRegisters(0,6);
    });

    //接收数据
    connect(m_modbus,&ModbusTcpClient::dataReceived,this,[this](const QVector<uint16_t> &data){
        //先测试数据是否真的收到了,在写一个数据解析函数
        for(int i = 0; i < data.size(); i++){
            qDebug()<<"接收到第:"<<i<<"个数据"<<data[i];
        }

    });
}

void AppManager::initConfig(const QString& overrideIp, int overridePort)
{
    // 1. 获取系统分配的标准配置目录 (Windows 下通常是 AppData/Local/AquaSys/ModbusMonitor)
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir dir(configDir);

    // 2. 检查目录是否存在，不存在则创建一整条路径
    if (!dir.exists()) {
        dir.mkpath(".");
        qInfo() << "首次运行，已创建系统配置目录:" << configDir;
    }

    // 3. 拼接出真正的绝对路径
    QString finalPath = dir.absoluteFilePath("config.json");

    // 4. 创建翻译官
    aquasys::ConfigLoader loader;

    // 5. 检查文件是否存在，不存在就当场写一份模板进去！
    if (!QFile::exists(finalPath)) {
        qWarning() << "未发现配置文件，正在系统目录生成标准模板...";
        loader.generateDefaultConfigFile(finalPath);
    }

    // 6. 正式加载配置
    m_config = loader.loadFromFile(finalPath);
    qInfo() << "配置加载完毕，当前使用的配置文件位于:" << finalPath;


    // 处理命令行传入的高优先级参数
    if (!overrideIp.isEmpty()) {
        m_config.endpoint.host = overrideIp; // 强行替换掉从 JSON 读出来的 IP
        qInfo() << "触发命令行覆盖！目标 IP 被强制修改为:" << overrideIp;
    }

    if (overridePort > 0) {
        m_config.endpoint.port = overridePort; // 强行替换掉从 JSON 读出来的 端口
        qInfo() << "触发命令行覆盖！目标端口被强制修改为:" << overridePort;
    }

    // 配置成功之后就然后进行连接
    if (m_modbus) {
        qInfo() << "中台管家下达指令：要求通讯兵连接" << m_config.endpoint.host << ":" << m_config.endpoint.port;
        m_modbus->connectDevice(m_config.endpoint.host, m_config.endpoint.port);
    } else {
        qCritical() << "严重错误：通讯模块未实例化！";
    }
}

void AppManager::setTemperature(double value)
{
    if(qFuzzyCompare(m_temperature, value)){ return; }
    m_temperature = value;
    emit temperatureChanged(m_temperature);
}

void AppManager::setUmidity(double value)
{
    if(qFuzzyCompare(m_humidity, value)){ return; }
    m_humidity = value;
    emit umidityChanged(m_humidity);
}

void AppManager::setIllumination(double value)
{
    if(qFuzzyCompare(m_illumination, value)){ return; }
    m_illumination = value;
    emit illuminationChanged(m_illumination);
}

void AppManager::setSoilhumidity(double value)
{
    if(qFuzzyCompare(m_soilhumidity, value)){ return; }
    m_soilhumidity = value;
    emit soilhumidityChanged(m_soilhumidity);
}

void AppManager::setGas(double value)
{
    if(qFuzzyCompare(m_gas, value)){ return; }
    m_gas = value;
    emit gasChanged(m_gas);
}

void AppManager::setRaindrop(double value)
{
    if(qFuzzyCompare(m_raindrop, value)){ return; }
    m_raindrop = value;
    emit raindropChanged(m_raindrop);
}

void AppManager::setProgressbar(int value)
{
    if(m_progressbar == value){ return; }
    m_progressbar = value;
    emit progressbarChanged(m_progressbar);
}

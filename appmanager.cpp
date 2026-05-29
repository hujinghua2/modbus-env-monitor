#include "appmanager.h"
#include <QDebug>
#include <QtMath>
#include <QQmlContext>

AppManager::AppManager(QObject *parent): QObject{parent}
{
    m_modbus = new ModbusTcpClient(this);

    init();

}

void AppManager::init()
{
    connect(m_modbus, &ModbusTcpClient::connected, this, [](){
        qInfo() << "底层通讯已成功连上 Modbus 设备！";
    });

    // 监听断开连接的报告
    connect(m_modbus, &ModbusTcpClient::disconnected, this, [](){
        qWarning() << "注意，底层 Modbus 设备已断开！";
    });

    // 监听底层抛出的任何报错（比如网络不通、句柄创建失败）
    connect(m_modbus, &ModbusTcpClient::errorOccurred, this, [](const QString &err){
        qCritical() << "通讯兵遭遇错误 ->" << err;
    });

    // 先写死连接本地电脑的 502 端口，用来做纯软件模拟测试
    qInfo() << "连接本地 127.0.0.1:5020 ...";
    m_modbus->connectDevice("127.0.0.1", 5020);
}

void AppManager::setTemperature(double value)
{
    if(qFuzzyCompare(m_temperature, value)){ return; }
    m_temperature = value;
    emit temperatureChanged(m_temperature);
}

void AppManager::setUmidity(double value)
{
    if(qFuzzyCompare(m_umidity, value)){ return; }
    m_umidity = value;
    emit umidityChanged(m_umidity);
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

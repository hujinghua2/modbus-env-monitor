#include "appmanager.h"
#include <QDebug>
#include <QtMath>
#include <QQmlContext>

AppManager::AppManager(QObject *parent): QObject{parent}
{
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

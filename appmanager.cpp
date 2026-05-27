#include "appmanager.h"

AppManager::AppManager(QObject *parent): QObject{parent}
{

}

void AppManager::Settemperature(double value)
{
    if(qFuzzyCompare(m_temperature,value)){
        return;
    }

    m_temperature = value;

    emit temperatureChanged(m_temperature);
}


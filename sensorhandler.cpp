#include "sensorhandler.h"
#include "appmanager.h"

void TemperatureHandler::update(AppManager* mgr, double value)  { mgr->setTemperature(value); }
void SoilHumidityHandler::update(AppManager* mgr, double value) { mgr->setSoilhumidity(value); }
void HumidityHandler::update(AppManager* mgr, double value)     { mgr->setHumidity(value); }
void IlluminationHandler::update(AppManager* mgr, double value) { mgr->setIllumination(value); }
void GasHandler::update(AppManager* mgr, double value)          { mgr->setGas(value); }
void RaindropHandler::update(AppManager* mgr, double value)     { mgr->setRaindrop(value); }

#ifndef SENSORHANDLER_H
#define SENSORHANDLER_H
#include <QString>

class AppManager;

class sensorhandler
{
public:
    virtual ~sensorhandler() = default;
    virtual QString keyword() const = 0;
    virtual void update(AppManager* mgr,double value) = 0;
};

class TemperatureHandler : public sensorhandler{
public:
    QString keyword() const override { return "温度";}
    void update(AppManager* mgr,double value) override;
};

class SoilHumidityHandler : public sensorhandler {
public:
    QString keyword() const override { return "土壤湿度"; }
    void update(AppManager* mgr, double value) override;
};

class HumidityHandler : public sensorhandler {
public:
    QString keyword() const override { return "湿度"; }
    void update(AppManager* mgr, double value) override;
};

class IlluminationHandler : public sensorhandler {
public:
    QString keyword() const override { return "光照"; }
    void update(AppManager* mgr, double value) override;
};

class GasHandler : public sensorhandler {
public:
    QString keyword() const override { return "有害气体"; }
    void update(AppManager* mgr, double value) override;
};

class RaindropHandler : public sensorhandler {
public:
    QString keyword() const override { return "雨滴"; }
    void update(AppManager* mgr, double value) override;
};
#endif // SENSORHANDLER_H

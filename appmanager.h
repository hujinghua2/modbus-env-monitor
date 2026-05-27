#ifndef APPMANAGER_H
#define APPMANAGER_H

#include <QObject>

class AppManager : public QObject
{
    Q_OBJECT
public:
    explicit AppManager(QObject *parent = nullptr);

    Q_PROPERTY(double temperature READ temperature WRITE Settemperature NOTIFY temperatureChanged FINAL);

public:

    double temperature() const { return m_temperature; }

    void Settemperature(double value);

private:
    double m_temperature{0.0};

signals:
    void temperatureChanged(double value);

public slots:

};

#endif // APPMANAGER_H

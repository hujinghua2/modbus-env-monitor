#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include "appmanager.h"
#include "logger.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setOrganizationName("MyCompany");
    app.setApplicationName("ModbusMonitor");
    Logger::initLog();

    qDebug()<<"日志系统已经成功启动!";

    AppManager myAppManager;

    QQmlApplicationEngine engine;

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.rootContext()->setContextProperty("backend", &myAppManager);
    engine.loadFromModule("Qt_Modbus_Project", "Main");


    return app.exec();
}

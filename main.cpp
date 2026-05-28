#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "appmanager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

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

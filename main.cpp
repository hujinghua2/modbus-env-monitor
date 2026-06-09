//#include <QGuiApplication>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QtCharts/QChartView>
#include "appmanager.h"
#include "logger.h"

int main(int argc, char *argv[])
{
    //QGuiApplication app(argc, argv);
    QApplication app(argc, argv);

    // 1. 软件上户口：这决定了你的配置模板会自动生成在系统的哪个文件夹下
    app.setOrganizationName("AquaSys");
    app.setApplicationName("ModbusMonitor");

    // 2. 启动日志系统
    Logger::initLog();
    qInfo() << "日志系统已经成功启动!";

    //命令行高优先级覆盖系统
    QCommandLineParser parser;
    parser.setApplicationDescription("工业 Modbus 采集网关");
    parser.addHelpOption(); // 自动支持 -h 弹出帮助文档

    // 准备监听 --ip 参数
    QCommandLineOption ipOption(QStringList() << "i" << "ip", "覆盖目标 IP 地址", "IP");
    parser.addOption(ipOption);

    // 准备监听 --port 参数
    QCommandLineOption portOption(QStringList() << "p" << "port", "覆盖目标端口", "Port");
    parser.addOption(portOption);

    // 开始扫描用户启动程序时敲的参数
    parser.process(app);

    // 3. 实例化大管家
    AppManager myAppManager;

    // 提取命令行参数（如果没有输入，就传空字符串和 0）
    QString overrideIp = parser.isSet(ipOption) ? parser.value(ipOption) : "";
    int overridePort = parser.isSet(portOption) ? parser.value(portOption).toInt() : 0;

    // 通知管家去读配置、连网络
    myAppManager.initConfig(overrideIp, overridePort);

    // 4. QML 引擎启动
    QQmlApplicationEngine engine;

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // 把管家暴露给前端 QML（前端就可以直接用 backend.xxx 来拿数据了）
    engine.rootContext()->setContextProperty("backend", &myAppManager);
    engine.loadFromModule("Qt_Modbus_Project", "Main");

    return app.exec();
}

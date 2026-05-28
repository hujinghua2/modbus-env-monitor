#include "logger.h"
#include <QMutex>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QCoreApplication>
#include <iostream>
#include <QtGlobal>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>

static QMutex g_logMutex;

void customMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg){
    //加锁,防止竞争
    QMutexLocker locker(&g_logMutex);
    //获取当前时间
    QString currentDateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

    //分等级
    QString level;
    switch(type){
        case QtDebugMsg:    level = "[DEBUG]"; break;
        case QtInfoMsg:     level = "[INFO ]"; break;
        case QtWarningMsg:  level = "[WARN ]"; break;
        case QtCriticalMsg: level = "[ERROR]"; break;
        case QtFatalMsg:    level = "[FATAL]"; break;
    }
    //拼装为完整日志信息
    QString logMessage = QString("%1 %2 %3").arg(currentDateTime).arg(level).arg(msg);

    //为了不影响我们在 Qt Creator 里看调试信息，原样输出一份到控制台
    //(因为一旦设置了拦截器，Qt 默认的控制台输出就会被屏蔽，所以我们要自己打印出来)
    std::cout<<logMessage.toLocal8Bit().constData()<<std::endl;

    // 核心：追加写入到本地操作系统的专门日志数据文件夹
    QString logDirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    // 检查这个文件夹存不存在，不存在就自动创建
    QDir dir;
    if (!dir.exists(logDirPath)) {
        dir.mkpath(logDirPath);
    }

    // 拼接出最终的日志文件绝对路径
    QString logFilePath = logDirPath + "/system_run.log";
    QFile file(logFilePath);

    if(file.open(QIODevice::WriteOnly | QIODevice::Append)){
        QTextStream textStream(&file);
        textStream << logMessage <<"\n";
        file.close();
    }
}

namespace Logger {
void initLog() {
    // 调用 Qt 底层，用我们的 customMessageHandler 替换系统默认的输出
    qInstallMessageHandler(customMessageHandler);
}
}


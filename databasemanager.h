#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QMutex>
#include <QVector>
#include <QTimer>

#define DATA_MAX_SIZE 50

struct Sample{
    QString name;
    double value;
    qint64 timestamp;
};

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);

private:
    void flushBuffer();

    QSqlDatabase m_db;
    QMutex m_mutex;

    QTimer *m_flushTimer;
    QVector<Sample> m_buffer;

public slots:
    void initDb(const QString& path);   //初始化数据库

    void appendSample(const QString& name, double value, qint64 timestamp);
};

#endif // DATABASEMANAGER_H

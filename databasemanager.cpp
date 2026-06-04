#include "databasemanager.h"
#include <QDebug>
#include <QSqlError>
#include <QDateTime>

DatabaseManager::DatabaseManager(QObject *parent) : QObject{parent} {
    m_flushTimer = new QTimer(this);
    m_flushTimer->setInterval(5000);    //5秒触发一次

    connect(m_flushTimer,&QTimer::timeout,this,[this](){
        if(m_buffer.isEmpty()) return;
        flushBuffer();
    });

    m_flushTimer->start();
}

void DatabaseManager::flushBuffer()
{
    // 1. 开启事务：把下面所有 INSERT 打包成一个原子操作，失败可整体回滚
    m_db.transaction();

    QSqlQuery q(m_db);

    // 2. 预编译 SQL 模板：? 是占位符，后续循环中只替换参数，不重新解析 SQL（性能优化）
    q.prepare("INSERT INTO telemetry(ts_ms, name, value, quality) VALUES(?, ?, ?, 'good')");

    // 3. 遍历缓冲区，逐条绑定参数并执行 INSERT
    for (const auto& item : m_buffer) {
        q.bindValue(0, item.timestamp);   // 绑定第 1 个 ? —— 时间戳（毫秒）
        q.bindValue(1, item.name);        // 绑定第 2 个 ? —— 传感器名称
        q.bindValue(2, item.value);       // 绑定第 3 个 ? —— 解析后的真实数值
        q.exec();                         // 执行当前 INSERT 语句，写入磁盘
    }

    // 4. 提交事务：确保缓冲区中所有数据原子地写入数据库，要么全成功，要么全失败
    m_db.commit();

    //只保存一万条数据,超过了就删除旧数据
    // QSqlQuery cleanup(m_db);
    // cleanup.exec(
    //     "DELETE FROM telemetry WHERE id NOT IN ("
    //     "SELECT id FROM telemetry ORDER BY id DESC LIMIT 10000"
    //     ")"
    //     );

    //只保留30天数据,超过了删除旧数据
    qint64 cutoff = QDateTime::currentMSecsSinceEpoch() - 2592000000LL;
    QSqlQuery cleanup(m_db);
    cleanup.prepare("DELETE FROM telemetry WHERE ts_ms < ?");
    cleanup.addBindValue(cutoff);
    cleanup.exec();

    // 5. 清空缓冲区，释放内存，重新开始攒下一批数据
    m_buffer.clear();
}

void DatabaseManager::initDb(const QString &path)
{
    if (m_db.isValid()) return;

    m_db = QSqlDatabase::addDatabase("QSQLITE");    //指定 SQLite 驱动
    m_db.setDatabaseName(path);     //设置数据库文件路径

    if(!m_db.open()){   //打开数据库
        qWarning()<<m_db.lastError().text()<<"sql数据库打开失败!";

    }else {
        qInfo()<<"数据库打开成功!";
    }

    //建表
    QSqlQuery q(m_db);

    q.exec("CREATE TABLE IF NOT EXISTS telemetry ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "ts_ms INTEGER NOT NULL,"
           "name TEXT NOT NULL,"
           "value REAL,"
           "quality TEXT)");

    //索引
    q.exec("CREATE INDEX IF NOT EXISTS idx_name ON telemetry(name)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_ts ON telemetry(ts_ms)");

}

void DatabaseManager::appendSample(const QString &name, double value, qint64 timestamp)
{
    if(name.isEmpty()) return;

    Sample data;
    data.name = name;
    data.value = value;
    data.timestamp = timestamp;
    m_buffer.push_back(data);

    if(m_buffer.size() >= DATA_MAX_SIZE){
        flushBuffer();
    }
}

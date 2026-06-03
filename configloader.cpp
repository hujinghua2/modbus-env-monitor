#include "config.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QFileInfo>

namespace aquasys {

Config ConfigLoader::loadFromFile(const QString& path)
{
    Config config;
    QFile file(path);

    // 打开文件防呆检查
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "【配置加载失败】找不到或无法打开文件:" << path;
        return config;
    }

    QByteArray fileData = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(fileData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qCritical() << "【JSON格式错误】:" << parseError.errorString();
        return config;
    }

    if (!jsonDoc.isObject()) {
        qCritical() << "【JSON格式错误】根节点必须是一个 Object！";
        return config;
    }

    qInfo() << "【配置中心】成功读取配置文件，开始解析...";
    return loadFromJson(jsonDoc.object());
}

Config ConfigLoader::loadFromJson(const QJsonObject& obj)
{
    Config config;

    if (obj.contains("endpoint") && obj["endpoint"].isObject()) {
        config.endpoint = parseEndpoint(obj["endpoint"].toObject());
    }

    if (obj.contains("items") && obj["items"].isArray()) {
        config.items = parseItems(obj["items"].toArray());
    }

    if (obj.contains("rules") && obj["rules"].isArray()) {
        config.rules = parseRules(obj["rules"].toArray());
    }

    config.dataFilePath = obj["dataFilePath"].toString();

    return config;
}

void ConfigLoader::generateDefaultConfigFile(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        // 使用 C++11 Raw String Literal，确保 JSON 格式整齐可读
        QString defaultJson = R"({
  "endpoint": {
    "host": "127.0.0.1",
    "port": 5020,
    "unitId": 1,
    "timeoutMs": 3000
  },
  "items": [
    { "name": "温度", "registerType": "UInt16", "address": 0, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "湿度", "registerType": "UInt16", "address": 1, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "光照", "registerType": "UInt16", "address": 2, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "土壤湿度", "registerType": "UInt16", "address": 3, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "有害气体", "registerType": "UInt16", "address": 4, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "雨滴", "registerType": "UInt16", "address": 5, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    { "name": "光照控制", "registerType": "Holding", "address": 10, "length": 1, "intervalMs": 500, "scale": 1.0, "access": "RW" }
  ],
  "rules": [],
  "dataFilePath": "./history_data.db"
})";

        file.write(defaultJson.toUtf8());
        file.close();
        qInfo() << "【配置中心】7 节点标准配置模板（含控制权限）生成完毕！";
    }
}

ModbusEndpoint ConfigLoader::parseEndpoint(const QJsonObject& obj) const
{
    ModbusEndpoint endpoint;
    endpoint.host = obj["host"].toString(endpoint.host);
    endpoint.port = obj["port"].toInt(endpoint.port);
    endpoint.unitId = obj["unitId"].toInt(endpoint.unitId);
    endpoint.timeoutMs = obj["timeoutMs"].toInt(endpoint.timeoutMs);
    return endpoint;
}

QVector<PollItem> ConfigLoader::parseItems(const QJsonArray& arr) const
{
    QVector<PollItem> items;
    for (int i = 0; i < arr.size(); ++i) {
        QJsonValue val = arr.at(i);
        if (!val.isObject()) continue;

        QJsonObject itemObj = val.toObject();
        PollItem item;

        item.name = itemObj["name"].toString();
        item.registerType = itemObj["registerType"].toString();
        item.address = itemObj["address"].toInt(item.address);
        item.length = itemObj["length"].toInt(item.length);
        item.intervalMs = itemObj["intervalMs"].toInt(item.intervalMs);
        item.scale = itemObj["scale"].toDouble(item.scale);
        item.access = itemObj.value("access").toString("RO");

        items.append(item);
    }
    return items;
}

QVector<RuleConfig> ConfigLoader::parseRules(const QJsonArray& arr) const
{
    QVector<RuleConfig> rules;
    for (int i = 0; i < arr.size(); ++i) {
        QJsonValue val = arr.at(i);
        if (!val.isObject()) continue;

        QJsonObject ruleObj = val.toObject();
        RuleConfig rule;

        rule.name = ruleObj["name"].toString();
        rule.type = ruleObj["type"].toString();
        rule.threshold = ruleObj["threshold"].toDouble(rule.threshold);
        rule.windowSeconds = ruleObj["windowSeconds"].toDouble(rule.windowSeconds);
        rule.rateLimit = ruleObj["rateLimit"].toDouble(rule.rateLimit);

        rules.append(rule);
    }
    return rules;
}

} // namespace aquasys

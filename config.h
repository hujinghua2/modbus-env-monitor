#ifndef CONFIG_H
#define CONFIG_H

#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>

namespace aquasys {
// 网络配置
struct ModbusEndpoint {

    QString host{"127.0.0.1"}; //ip地址
    int port{5020};             //端口
    int unitId{1};              //数据起始地址
    int timeoutMs{500};        //500毫秒无响应就断开连接
};

// 传感器轮询项配置
struct PollItem {
    QString name;           //名字
    QString registerType;   //类型
    int address{0};         //起始地址
    int length{1};          //长度
    int intervalMs{1000};   //读取时间
    double scale{0.1};      //系数
    QString access;         //读写权限
};

// 报警规则配置
struct RuleConfig {
    QString name;
    QString type;
    double threshold{0.0};
    double windowSeconds{10.0};
    double rateLimit{0.0};
};

struct Config {
    ModbusEndpoint endpoint;
    QVector<PollItem> items;
    QVector<RuleConfig> rules;
    QString dataFilePath;
};

struct WriteTask {
    int address;      // 要写入的寄存器地址
    uint16_t value;   // 要写入的真实数值（反算倍率后的整数）
};

// 配置加载器,加载解析文件中的配置
class ConfigLoader {
public:
    // 暴露接口：传入文件路径，返回配置本
    Config loadFromFile(const QString& path);
    Config loadFromJson(const QJsonObject& obj);
    void generateDefaultConfigFile(const QString& path);

private:
    // 内部专门负责解析各个模块的私有函数
    ModbusEndpoint parseEndpoint(const QJsonObject& obj) const;
    QVector<PollItem> parseItems(const QJsonArray& arr) const;
    QVector<RuleConfig> parseRules(const QJsonArray& arr) const;
};
}

#endif // CONFIG_H

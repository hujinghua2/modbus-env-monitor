#include <QDebug>
#include <QtMath>
#include <QQmlContext>
#include <QTimer>
#include <QStandardPaths>
#include <QDir>
#include "appmanager.h"
#include "modbusparser.h"


AppManager::AppManager(QObject *parent): QObject{parent}
{
    m_modbus = new ModbusTcpClient(nullptr);
    pollingTimer = new QTimer(this);
    pollingTimer->setInterval(50);      //使用了时间轮询调度器

    reconnectTimer = new QTimer(this);

    //把modbus数据收发类移动到子线程运行
    m_thread_modbus = new QThread(this);       //创建线程
    m_modbus->moveToThread(m_thread_modbus);   //把m_modbus移动到线程中
    m_thread_modbus->start();                  //启动事件循环

    m_sql = new DatabaseManager(nullptr);   //实例化数据库
    m_thread_sql = new QThread(this);
    m_sql->moveToThread(m_thread_sql);
    m_thread_sql->start();

    //看门狗部分
    watchdogTimer = new QTimer(this);
    watchdogTimer->setInterval(WATCHDOG_INTERVAL);

    init();
}

AppManager::~AppManager()
{
    qDeleteAll(m_handlers);
    m_handlers.clear();

    m_thread_modbus->quit();   // 通知子线程事件循环退出
    m_thread_modbus->wait();   // 阻塞等待子线程彻底结束

    m_thread_sql->quit();   // 通知子线程事件循环退出
    m_thread_sql->wait();   // 阻塞等待子线程彻底结束

    delete m_modbus;
    delete m_sql;
}

void AppManager::init()
{
    binding_Signals();  //先绑定信号
    dispose_Signals();  //在处理信号

    // 注册 Handler 表（注意顺序："土壤湿度"必须在"湿度"前面！）
    m_handlers = {
        new SoilHumidityHandler(),
        new TemperatureHandler(),
        new HumidityHandler(),
        new IlluminationHandler(),
        new GasHandler(),
        new RaindropHandler(),
    };
}


void AppManager::binding_Signals()
{
    //modbus部分
    connect(this,&AppManager::threadConnectDevice,m_modbus,&ModbusTcpClient::connectDevice); //发送连接modbus信号
    connect(this,&AppManager::threadDisconnectDevice,m_modbus,&ModbusTcpClient::disconnectDevice); //断开连接
    connect(this,&AppManager::threadReadRegisters,m_modbus,&ModbusTcpClient::readRegisters); //发送读数据信号
    connect(this,&AppManager::threadWriteRegisters,m_modbus,&ModbusTcpClient::writeRegisters); //发送写数据信号

    //Sql部分
    connect(this,&AppManager::threadConnectSql,m_sql,&DatabaseManager::initDb);
    connect(this,&AppManager::threadSendData,m_sql,&DatabaseManager::appendSample);
}

void AppManager::dispose_Signals()
{
    //监听连接
    connect(m_modbus, &ModbusTcpClient::connected, this, [this](){
        qInfo() << "底层通讯已成功连上 Modbus 设备！";
        reconnectTimer->stop();
        m_reconnectInterval = 2000;
        m_isConnected = true;
        emit isConnectedChanged();

        pollingTimer->start();

        watchdogTimer->start();
        m_lastSuccessTime = QDateTime::currentMSecsSinceEpoch();
    });

    // 监听断开连接
    connect(m_modbus, &ModbusTcpClient::disconnected_error, this, [this](const QString &err){
        qWarning() << "注意，底层 Modbus 设备已断开！" <<err;

        m_isConnected = false;
        emit isConnectedChanged();

        pollingTimer->stop();

        //后续出错,做特殊处理
        //清空集合中的传感器起始地址,方便网络重新连接后继续使用,如果不清空,网络重连之后可能会出问题
        m_busyAddresses.clear();
        reconnectTimer->start(m_reconnectInterval);

        watchdogTimer->stop();
    });

    connect(reconnectTimer,&QTimer::timeout,this,[this](){
        qWarning() << "正在尝试重连...";
        emit threadConnectDevice(m_config.endpoint.host, m_config.endpoint.port,m_config.endpoint.unitId);
        m_reconnectInterval = qMin(m_reconnectInterval*2, 30000);
        reconnectTimer->setInterval(m_reconnectInterval);
    });

    // // 监听底层抛出的任何报错（比如网络不通、句柄创建失败）
    // connect(m_modbus, &ModbusTcpClient::errorOccurred, this, [this](const QString &err){
    //     qCritical() << "通讯兵遭遇错误 ->" << err;

    //     //后续出错,做特殊处理
    //     //清空集合中的传感器起始地址,方便网络重新连接后继续使用,如果不清空,网络重连之后可能会出问题
    //     m_busyAddresses.clear();

    // });

    // 读取数据时的任何报错
    connect(m_modbus, &ModbusTcpClient::readError, this, [this](int startAddress, const QString &errorMsg){
        qWarning() << "注意,数据读取失败数据起始地址是:" <<startAddress;
        //先在集合中把这个起始地址删除,好重新读取
        m_busyAddresses.remove(startAddress);

        //设定下一次的读取时间
        for(auto& item : m_config.items){
            if(item.address == startAddress){
                m_nextReadTimes[startAddress] = QDateTime::currentMSecsSinceEpoch() + item.intervalMs;
                break;
            }
        }

    });

    //数据写入成功
    connect(m_modbus, &ModbusTcpClient::writeSucceed, this, [this](int startAddress, int value){

        qInfo()<<"数据写入成功["<<startAddress<<"]"<<value;
        m_busyAddresses.remove(startAddress);
        m_lastSuccessTime = QDateTime::currentMSecsSinceEpoch();
    });

    // 每次成功收到数据，刷新时间戳
    connect(m_modbus, &ModbusTcpClient::dataReceived, this, [this](){
        m_lastSuccessTime = QDateTime::currentMSecsSinceEpoch();
    });

    connect(watchdogTimer, &QTimer::timeout, this, [this](){
        qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_lastSuccessTime;
        if (elapsed > WATCHDOG_TIMEOUT) {
            qWarning() << "看门狗：已" << elapsed/1000 << "秒无数据，强制重连";
            emit threadDisconnectDevice();  // 踢断 → disconnected_error → 重连链路启动
        }
    });

    //读取modbus数据 为时间轮询调度器,允许每一个传感器有自己的心跳读取时间
    connect(pollingTimer,&QTimer::timeout,this,[this](){

        if(!m_writeQueue.isEmpty()){
            if(!m_busyAddresses.isEmpty()) return;

            aquasys::WriteTask task = m_writeQueue.dequeue();
            m_busyAddresses.insert(task.address);

            //m_modbus->writeRegisters(task.address,task.value);    //写数据
            emit threadWriteRegisters(task.address,task.value);
            return;
        }

        qint64 now = QDateTime::currentMSecsSinceEpoch();   //当前时间

        for(auto& item : m_config.items){   //如果在集合中,也就是一直未响应的传感器,就跳过,避免重复读取
            if(m_busyAddresses.contains(item.address)){
                continue;
            }

            qint64 nextReadTime = m_nextReadTimes.value(item.address,0); //在集合中寻找有没有这个起始地址,如果没有就是0,相当于立马读取一次
            if(now >= nextReadTime  && item.access == "RO"){    //如果读取时间>=当前时间就说明到点了,执行程序
                m_busyAddresses.insert(item.address);   //加入集合,避免读取失败或者重复读取,类似于锁
                //m_modbus->readRegisters(item.address,item.length);  //读取
                emit threadReadRegisters(item.address,item.length);
            }
        }
    });

    //接收modbus数据然后进行处理
    connect(m_modbus,&ModbusTcpClient::dataReceived,this,[this](int startAddress,const QVector<uint16_t> &data){
        if(data.isEmpty()) return;

        m_busyAddresses.remove(startAddress);   //读到数据了,第一件事就是先删除集合,也就是解锁

        // 1. 遍历清单中的每一个传感器
        for(const auto& item : m_config.items){

            // 2. 核心计算：算出这个传感器在当前数据包里的“相对位置”
            // 假设 startAddress 是 0，item.address 是 2，那它就在 data[2]
            // 假设 startAddress 是 100，item.address 是 102，那它就在 data[102-100] 即 data[2]
            int localIndex = item.address - startAddress;

            // 3. 安全性检查：确认这个传感器的数据确实在这次收到的包里
            // 注意：如果是 Float32，你需要占 2 个位置，所以检查 localIndex + 1
            int requiredLen = (item.registerType == "Float32") ? 2 : 1;

            if (localIndex < 0 || (localIndex + requiredLen) > data.size()) {
                // 这个传感器的数据不在本次读取的范围内，直接跳过
                continue;
            }

            //到这里肯定就是当前的传感器了,为了以后一次性读取多给数据做准备
            qint64 now = QDateTime::currentMSecsSinceEpoch();   //当前时间
            m_nextReadTimes[item.address] = now + item.intervalMs;  //设定下一次的读取时间,没有没有这个key会自动创建

            // 4. 解析逻辑 (使用 localIndex 而不是 item.address！)
            double realValue = 0.0;

            if (item.registerType == "UInt16" || item.registerType == "Holding") {
                realValue = ModbusParser::parseUInt16(data.at(localIndex), item.scale);
            }
            else if (item.registerType == "Int16") {
                realValue = ModbusParser::parseInt16(data.at(localIndex), item.scale);
            }
            else if (item.registerType == "Float32") {
                realValue = ModbusParser::parseFloat32(data.at(localIndex), data.at(localIndex + 1));
            }

            qDebug()<<"接收到数据:["<<startAddress<<"]"<<realValue;

            //折线图推送部分
            qint64 nextPush = m_nextChartPushTime.value(item.name,0);

            if(now >= nextPush){
                emit chartPointReady(item.name,realValue,nextPush);
                m_nextChartPushTime[item.name] = now + NEXT_PICTURE_TIME;
            }


            //把数据发送到sql数据库中
            emit threadSendData(item.name,realValue,now);

            bool handled = false;
            for(auto* handler : m_handlers){
                if(item.name.contains(handler->keyword())){
                    handler->update(this,realValue);
                    handled = true;
                    break;
                }
            }

            if(!handled){
                qWarning() << "未找到对应的传感器名称处理逻辑:" << item.name;
            }

            // // 根据Config的名称把对应的数据发给QML
            // if (item.name.contains("温度")) {
            //     setTemperature(realValue);
            // }
            // else if (item.name.contains("土壤湿度")) {
            //     setSoilhumidity(realValue); // 必须先判断“土壤湿度”，否则会被下面的“湿度”拦截
            // }
            // else if (item.name.contains("湿度")) {
            //     setHumidity(realValue);
            // }
            // else if (item.name.contains("光照")) {
            //     setIllumination(realValue);
            // }
            // else if (item.name.contains("有害气体")) {
            //     setGas(realValue);
            // }
            // else if (item.name.contains("雨滴")) {
            //     setRaindrop(realValue);
            // }
            // else {
            //     qWarning() << "未找到对应的传感器名称处理逻辑:" << item.name;
            // }
        }
    });
}

void AppManager::initConfig(const QString& overrideIp, int overridePort)
{
    // 1. 获取系统分配的标准配置目录 (Windows 下通常是 AppData/Local/AquaSys/ModbusMonitor)
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir dir(configDir);

    // 2. 检查目录是否存在，不存在则创建一整条路径
    if (!dir.exists()) {
        dir.mkpath(".");
        qInfo() << "首次运行，已创建系统配置目录:" << configDir;
    }

    // 3. 拼接出真正的绝对路径
    QString finalPath = dir.absoluteFilePath("config.json");

    // 4. 创建翻译官
    aquasys::ConfigLoader loader;

    // 5. 检查文件是否存在，不存在就当场写一份模板进去！
    if (!QFile::exists(finalPath)) {
        qWarning() << "未发现配置文件，正在系统目录生成标准模板...";
        loader.generateDefaultConfigFile(finalPath);
    }

    // 6. 正式加载配置
    m_config = loader.loadFromFile(finalPath);
    qInfo() << "配置加载完毕，当前使用的配置文件位于:" << finalPath;


    // 处理命令行传入的高优先级参数
    if (!overrideIp.isEmpty()) {
        m_config.endpoint.host = overrideIp; // 强行替换掉从 JSON 读出来的 IP
        qInfo() << "触发命令行覆盖！目标 IP 被强制修改为:" << overrideIp;
    }

    if (overridePort > 0) {
        m_config.endpoint.port = overridePort; // 强行替换掉从 JSON 读出来的 端口
        qInfo() << "触发命令行覆盖！目标端口被强制修改为:" << overridePort;
    }

    // 配置成功之后就然后进行连接
    if (m_modbus) {
        qInfo() << "中台管家下达指令：要求通讯兵连接" << m_config.endpoint.host << ":" << m_config.endpoint.port;
        //m_modbus->connectDevice(m_config.endpoint.host, m_config.endpoint.port,m_config.endpoint.unitId);
        emit threadConnectDevice(m_config.endpoint.host, m_config.endpoint.port,m_config.endpoint.unitId);
    } else {
        qCritical() << "严重错误：通讯模块未实例化！";
    }

    //初始化sql数据库
    QString dbPath = configDir + "/history.db";
    emit threadConnectSql(dbPath);

    m_configWatcher = new QFileSystemWatcher(this);
    m_configWatcher->addPath(finalPath);

    connect(m_configWatcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path){
        qInfo() << "检测到配置文件变化，正在热重载...";
        aquasys::ConfigLoader loader;
        m_config = loader.loadFromFile(path);
        qInfo() << "配置已重新加载！";
        emit threadDisconnectDevice();   // 断开连接
        m_configWatcher->addPath(path);  // 编辑器删旧建新导致 inode 变，重新监听
    });

    //把配置文件读取到的IP和端口推送到QML界面中
    m_ipAddress = m_config.endpoint.host;
    m_port = m_config.endpoint.port;
    emit ipAddressChanged();
    emit portChanged();
}

void AppManager::setTemperature(double value)
{
    if(qFuzzyCompare(m_temperature, value)){ return; }
    m_temperature = value;
    emit temperatureChanged(m_temperature);
}

void AppManager::setHumidity(double value)
{
    if(qFuzzyCompare(m_humidity, value)){ return; }
    m_humidity = value;
    emit humidityChanged(m_humidity);
}

void AppManager::setIllumination(double value)
{
    if(qFuzzyCompare(m_illumination, value)){ return; }
    m_illumination = value;
    emit illuminationChanged(m_illumination);
}

void AppManager::setSoilhumidity(double value)
{
    if(qFuzzyCompare(m_soilhumidity, value)){ return; }
    m_soilhumidity = value;
    emit soilhumidityChanged(m_soilhumidity);
}

void AppManager::setGas(double value)
{
    if(qFuzzyCompare(m_gas, value)){ return; }
    m_gas = value;
    emit gasChanged(m_gas);
}

void AppManager::setRaindrop(double value)
{
    if(qFuzzyCompare(m_raindrop, value)){ return; }
    m_raindrop = value;
    emit raindropChanged(m_raindrop);
}

void AppManager::setProgressbar(int value)
{
    if(m_progressbar == value){ return; }
    m_progressbar = value;
    emit progressbarChanged(m_progressbar);

    writeValueByName("光照控制",value);
}

void AppManager::writeValueByName(const QString &name, double uiValue)
{
    for(const auto& item : m_config.items){
        if(item.name == name){
            m_writeQueue.enqueue({item.address,static_cast<uint16_t>(uiValue)});
            emit threadSendData(item.name,uiValue,QDateTime::currentMSecsSinceEpoch());
            return;
        }
    }
}

void AppManager::reconnectWithParams(const QString &ip, int port)
{
    //修改配置中的ip和地址
    m_config.endpoint.host = ip;
    m_config.endpoint.port = port;

    //推送QML显示的数据
    m_ipAddress = ip;
    m_port = port;
    emit ipAddressChanged();
    emit portChanged();

    qInfo() << "用户触发热重载:" << ip << ":" << port;
    emit threadDisconnectDevice();  // 断开连接,触发自动连接
}

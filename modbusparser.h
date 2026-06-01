#ifndef MODBUSPARSER_H
#define MODBUSPARSER_H

#include <QtGlobal>

class ModbusParser
{
public:
    // 基础单寄存器解析 (16位)

    // 1. 无符号 16 位整数 (UInt16): 最常见，范围 0 ~ 65535
    static double parseUInt16(quint16 reg, double scale = 1.0);

    // 2. 有符号 16 位整数 (Int16): 适用于可能出现零下的温度，范围 -32768 ~ 32767
    static double parseInt16(quint16 reg, double scale = 1.0);


    // 高级双寄存器解析 (32位，需要消耗 2 个 Modbus 地址)

    // 3. 无符号 32 位整数 (UInt32)
    static double parseUInt32(quint16 highReg, quint16 lowReg, double scale = 1.0);

    // 4. 标准 32 位浮点数 (Float32 / IEEE 754)
    // 注意：浮点数本身就带小数，通常不需要乘以 scale
    static float parseFloat32(quint16 highReg, quint16 lowReg);

    // 5. 应对“变态”厂家的浮点数 (Float32_CDAB)
    // 有些仪表的两个寄存器是反着发的（字反序），必须用这个专门的函数解析
    static float parseFloat32_CDAB(quint16 reg1, quint16 reg2);

};

#endif // MODBUSPARSER_H

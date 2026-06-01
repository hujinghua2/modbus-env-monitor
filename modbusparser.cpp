#include "modbusparser.h"

// 1. 无符号 16 位：最简单，直接乘系数
double ModbusParser::parseUInt16(quint16 reg, double scale)
{
    return reg * scale;
}

// 2. 有符号 16 位：底层补码强转
double ModbusParser::parseInt16(quint16 reg, double scale)
{
    // 如果原始数据是 65535，强转为 qint16 后，C++ 底层会自动按补码把它翻译成 -1
    qint16 signedValue = static_cast<qint16>(reg);
    return signedValue * scale;
}

// 3. 无符号 32 位：移位拼接
double ModbusParser::parseUInt32(quint16 highReg, quint16 lowReg, double scale)
{
    // 把高位寄存器左移 16 位，然后和低位寄存器做“或”运算拼起来
    quint32 combined = (static_cast<quint32>(highReg) << 16) | lowReg;
    return combined * scale;
}

// 4. 标准 32 位浮点数 (ABCD 字节序)
float ModbusParser::parseFloat32(quint16 highReg, quint16 lowReg)
{
    // 经典的“共用体（Union）”黑魔法，专门用来欺骗编译器的类型检查
    union {
        quint32 i;
        float f;
    } u;

    // 先把字节当成普通整数拼好
    u.i = (static_cast<quint32>(highReg) << 16) | lowReg;

    // 然后直接从共用体里把这 4 个字节当成 float 读出来！
    return u.f;
}

// 5. 应对字反序的浮点数 (CDAB 字节序)
float ModbusParser::parseFloat32_CDAB(quint16 reg1, quint16 reg2)
{
    union {
        quint32 i;
        float f;
    } u;

    // 故意把 reg2 放在高位，reg1 放在低位拼起来
    u.i = (static_cast<quint32>(reg2) << 16) | reg1;

    return u.f;
}

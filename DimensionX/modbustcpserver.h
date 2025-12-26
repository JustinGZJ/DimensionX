#ifndef MODBUSTCPSERVER_H
#define MODBUSTCPSERVER_H


#include <stdint.h>
#include <stdio.h>
#include <vector>

#if 0
0x ：离散量输出，可读 / 可写【对应PLC: DO】线圈类地址：00000~09999。使用功能码：01、05、15
1x ：离散量输入16位，只读【对应PLC : DI】触点类地址：10000~19999。使用功能码：02
3x ：输入寄存器16位，只读【对应PLC : AI】类地址：30000~39999。使用功能码：04
4x ：保持寄存器，可读 / 可写【对应PLC : AO】类地址：40000~49999。使用功能码：03、06、16

功能码定义：
01（0x01 / 01H）读 - 线圈
02（0x02 / 02H）读 - 离散量输入
03（0x03 / 03H）读 - 保持寄存器
04（0x04 / 04H）读 - 输入寄存器
05（0x05 / 05H）写 - 单个线圈
06（0x06 / 06H）写 - 单个寄存器
15（0x0F / 0FH）写 - 多个线圈
16（0x10 / 10H）写 - 多个寄存器
#endif


#define AREA_DO 0
#define AREA_DI 1
#define AREA_AI 2
#define AREA_AO 3

//changeValue(int area = AREA_DO, int Adress = 0, int len = 1);

#ifdef USE_QT
#include <QThread>
class ModbusTCPServer : public QThread {
    Q_OBJECT
signals:
    void changeValue(int, int, int);
private:
#else
#include <functional>
class ModbusTCPServer {
public:
    std::function<void(int, int, int)> changeValue = nullptr;
private:
#endif
    using uint8_t = unsigned char;
    using SOCKET = __int64;
public:
    ModbusTCPServer(int port = 502);
    ~ModbusTCPServer();
    void run();
    std::vector<uint16_t>& getData() { return data; }

private:
    void handleClient(SOCKET client_socket);
    int processRequest(uint8_t* request, int request_len, uint8_t* response);
    int processReadHoldingRegisters(uint8_t* request, int request_len,
                                    uint8_t* response);
    int processReadInputRegisters(uint8_t* request, int request_len, uint8_t* response);
    int processWriteMultipleHoldingRegisters(uint8_t* request, int request_len, uint8_t* response);

    SOCKET server_socket;
    int port = 502;
    std::vector<uint16_t> data;
};
#endif // MODBUSTCPSERVER_H

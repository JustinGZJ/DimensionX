#include "modbustcpserver.h"
#include <iterator>
#include <winsock2.h>
#include <iostream>
#include <vector>

#pragma comment(lib, "ws2_32.lib")


void print_data(unsigned char * data, int len){
    for(int i =0 ;i <len; i++)
    {
        printf_s("%02X ", data[i]);
    }
    printf_s("\n");
}

ModbusTCPServer::ModbusTCPServer(int port) : port(port) {
    // Initialize Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        exit(1);
    }

    // Create a socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        exit(1);
    }

    // Bind the socket
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_socket, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed." << std::endl;
        closesocket(server_socket);
        WSACleanup();
        exit(1);
    }

    // Listen for incoming connections
    if (listen(server_socket, 1) == SOCKET_ERROR) {
        std::cerr << "Listen failed." << std::endl;
        closesocket(server_socket);
        WSACleanup();
        exit(1);
    }

    // Initialize Modbus data
    data.resize(50000, 0);
}

ModbusTCPServer::~ModbusTCPServer() {
    closesocket(server_socket);
    WSACleanup();
}

void ModbusTCPServer::run() {
    std::cout << "Waiting for connections on port " << port << "..." << std::endl;

    while (true) {
        sockaddr_in client_addr;
        int client_addr_size = sizeof(client_addr);
        SOCKET client_socket = accept(
            server_socket, (struct sockaddr *)&client_addr, &client_addr_size);

        if (client_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed." << std::endl;
            continue;
        }

        std::cout << "Client connected." << std::endl;

        handleClient(client_socket);

        closesocket(client_socket);
        std::cout << "Client disconnected." << std::endl;
    }
}

void ModbusTCPServer::handleClient(SOCKET client_socket) {
    uint8_t request[260];
    int request_len;

    while ((request_len =
            recv(client_socket, (char *)request, sizeof(request), 0)) > 0) {
        if (request_len < 8) {
            std::cerr << "Invalid request length." << std::endl;
            continue;
        }

        //print_data((unsigned char*)request, request_len);
        uint8_t response[260];
        int response_len = processRequest(request, request_len, response);
        // print_data((unsigned char*)response, response_len);

        if (response_len > 0) {
            send(client_socket, (char *)response, response_len, 0);
        }
    }
}

int ModbusTCPServer::processRequest(uint8_t *request, int request_len, uint8_t *response) {
    // Extract Modbus TCP header
    uint16_t transaction_id = (request[0] << 8) | request[1];
    uint16_t protocol_id = (request[2] << 8) | request[3];
    uint16_t length = (request[4] << 8) | request[5];
    uint8_t unit_id = request[6];
    uint8_t function_code = request[7];

    if (protocol_id != 0 || length != request_len - 6) {
        std::cerr << "Invalid Modbus TCP header." << std::endl;
        return 0;
    }

    // Prepare response header
    response[0] = request[0];
    response[1] = request[1];
    response[2] = request[2];
    response[3] = request[3];
    response[4] = 0;
    response[5] = 3; // Length of the response (unit id + function code + data length)
    response[6] = unit_id;
    response[7] = function_code;

    // Process function code
    switch (function_code) {
    //case 0x01:
    //  return processReadCoils(request, request_len, response);
    case 0x03: // Read Holding Registers
        return processReadHoldingRegisters(request, request_len, response);
    case 0x04: // Read Input Registers
        return processReadInputRegisters(request, request_len, response);
        // case 0x05:
        //    return processWriteSingleCoil(request, request_len, response);
        //case 0xF:
        //return processWriteMultipleCoils(request, request_len, response);
    case 0x10: // Write Multiple Holding Registers
        return processWriteMultipleHoldingRegisters(request, request_len, response);
    default:
        std::cerr << "Unsupported function code: " << (int)function_code << std::endl;
        return 0;
    }
}

int ModbusTCPServer::processReadHoldingRegisters(uint8_t *request, int request_len,
                                                 uint8_t *response) {
    if (request_len < 12) {
        std::cerr << "Invalid Read Holding Registers request length." << std::endl;
        return 0;
    }

    uint16_t start_address = (request[8] << 8) | request[9];
    uint16_t quantity = (request[10] << 8) | request[11];

    if (start_address + quantity > data.size()) {
        std::cerr << "Invalid address range." << std::endl;
        return 0;
    }

    response[5] = 3 + quantity * 2; // Update length
    response[8] = quantity * 2;     // Byte count

    for (int i = 0; i < quantity; i++) {
        response[9 + i * 2] = data[start_address + i + 40000] >> 8;
        response[10 + i * 2] = data[start_address + i + 40000] & 0xFF;
    }

    return 9 + quantity * 2;
}

int ModbusTCPServer::processReadInputRegisters(uint8_t* request, int request_len, uint8_t* response) {
    if (request_len < 12) {
        std::cerr << "Invalid Read Input Registers request length." << std::endl;
        return 0;
    }

    uint16_t start_address = (request[8] << 8) | request[9];
    uint16_t quantity = (request[10] << 8) | request[11];

    if (start_address + quantity > data.size()) {
        std::cerr << "Invalid address range." << std::endl;
        return 0;
    }

    response[5] = 3 + quantity * 2; // Update length
    response[8] = quantity * 2; // Byte count

    for (int i = 0; i < quantity; i++) {
        response[9 + i * 2] = data[start_address + i + 30000] >> 8;
        response[10 + i * 2] = data[start_address + i + 30000] & 0xFF;
    }

    return 9 + quantity * 2;
}

int ModbusTCPServer::processWriteMultipleHoldingRegisters(uint8_t* request, int request_len, uint8_t* response) {
    if (request_len < 13) {
        std::cerr << "Invalid Write Multiple Holding Registers request length." << std::endl;
        return 0;
    }

    uint16_t start_address = (request[8] << 8) | request[9];
    uint16_t quantity = (request[10] << 8) | request[11];
    uint8_t byte_count = request[12];

    if (start_address + quantity > data.size() || byte_count != quantity * 2) {
        std::cerr << "Invalid address range or byte count." << std::endl;
        return 0;
    }

    for (int i = 0; i < quantity; i++) {
        data[start_address + i + 40000] = (request[13 + i * 2] << 8) | request[14 + i * 2];
    }

#ifdef USE_QT
    emit changeValue(AREA_AO, (int)start_address, (int)quantity);
#else
    if(nullptr != changeValue){
        changeValue(AREA_AO, (int)start_address, (int)quantity);
    }
#endif

    // Echo the request back in the response
    response[5] = 6; // Update length
    response[8] = request[8];
    response[9] = request[9];
    response[10] = request[10];
    response[11] = request[11];

    return 12;
}

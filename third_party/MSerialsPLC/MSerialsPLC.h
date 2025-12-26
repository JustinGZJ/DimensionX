#pragma once

#include <iostream>
#include <mutex>
#include <vector>


#ifdef __CONNECT_API__
#define CONNECT_API     _declspec(dllexport) 
#else
#define CONNECT_API     _declspec(dllimport) 
#endif

class MByteArray
{

public:
	typedef unsigned char storage_type;
	typedef const char value_type;
	typedef size_t size_type;
	typedef value_type& reference;
	typedef value_type& const_reference;
	typedef value_type* pointer;
	typedef value_type* const_pointer;

	typedef pointer iterator;
	typedef const_pointer const_iterator;
	typedef std::reverse_iterator<iterator> reverse_iterator;
	typedef std::reverse_iterator<const_iterator> const_reverse_iterator;

private:
	storage_type* m_data = nullptr;
	size_t m_size = 0;
	size_t m_reserved = 0;
	std::mutex mtx;

public:
	MByteArray() {}

	MByteArray(const MByteArray& mByteArray) {
		std::lock_guard<std::mutex> lck(mtx);
		if (mByteArray.size() < 1) {
			m_size = 0;
			return;
		}
		m_reserved = 2 * mByteArray.size();
		m_data = new storage_type[m_reserved];
		memset(m_data, 0x0, m_reserved);
		memcpy(m_data, mByteArray.data(), mByteArray.size());
		m_size = mByteArray.size();
	}


	void operator=(const MByteArray& mByteArray)
	{
		std::lock_guard<std::mutex> lck(mtx);
		if (mByteArray.size() < 1) {
			m_size = 0;
			return;
		}
		m_reserved = 2 * mByteArray.size();
		m_data = new storage_type[m_reserved];
		memset(m_data, 0x0, m_reserved);
		memcpy(m_data, mByteArray.data(), mByteArray.size());
		m_size = mByteArray.size();
	}


	~MByteArray() { delete m_data; }

	void empty() {
		std::lock_guard<std::mutex> lck(mtx);
		m_size = 0;
	}

	size_t size(void) const { return m_size; }

	bool isEmtpy(void) { return !m_size; }

	void resize(size_t size) {
		std::lock_guard<std::mutex> lck(mtx);
		if (size < 1) {
			delete m_data;
			m_data = nullptr;
			m_size = m_reserved = 0;
			return;
		}
		else if (nullptr != m_data) {
			if (size < m_reserved) {
				m_size = size;
			}
			else {
				storage_type* temp = new storage_type[m_size];
				memcpy(temp, m_data, m_size);
				delete m_data;
				m_reserved = 2 * size;
				m_data = new storage_type[m_reserved];
				memcpy(m_data, temp, m_size);
				m_size = size;
				delete temp;
			}
		}
		else
		{
			m_reserved = 2 * size;
			m_data = new storage_type[m_reserved];
			m_size = size;
		}
		if (nullptr == m_data) {
			m_size = 0;
			m_reserved = 0;
			throw std::exception("allocate memory failed");
		}
	}

	storage_type* data(void) const { return m_data; }

	void copyData(const unsigned char* data, size_t len) {
		std::lock_guard<std::mutex> lck(mtx);
		size_t NeedLen = len + 2;
		if (NeedLen < m_reserved) {
			memset(m_data, 0x0, NeedLen);
			memcpy(m_data, data, len);
			m_size = len;
		}
		else
		{
			m_reserved = 2 * NeedLen;
			m_data = new storage_type[m_reserved];
			memset(m_data, 0x0, NeedLen);
			memcpy(m_data, data, len);
			m_size = len;
		}
	}

	void copyData(const char* data, size_t len) {
		std::lock_guard<std::mutex> lck(mtx);
		size_t NeedLen = len + 2;
		if (NeedLen < m_reserved) {
			memset(m_data, 0x0, NeedLen);
			memcpy(m_data, data, len);
			m_size = len;
		}
		else
		{
			m_reserved = 2 * NeedLen;
			m_data = new storage_type[m_reserved];
			memset(m_data, 0x0, NeedLen);
			memcpy(m_data, data, len);
			m_size = len;
		}
	}

	void printHex() {
		for (int i = 0; i < m_size; i++) {
			char msg[4];
			sprintf_s(msg, "%02X", m_data[i]);
			printf_s(msg);
		}
		printf_s("\n");
	}

	void printASCII() {
		std::cout << m_data << std::endl;
	}
};


#ifdef __cplusplus
//extern "C"
//{
#endif

#define ERROR_NONE 0
#define ERROR_SOFTWAREELMENT -1
#define ERROR_LOST -2

CONNECT_API bool SocketInit(const char* Address = "192.168.0.1", int __htons = 4999);

CONNECT_API __int64 GetHostByIndex(int WhichHost = 0);

CONNECT_API int CurrentSocketNum();

CONNECT_API void SocketClear();

CONNECT_API void setTryTimes(int time = 3);
//mitusbishi : X Y B M L SM SD D R ZR TN TS CN CS
//for example MC_ReadShorts("X", 1, 32); to read data from x 
CONNECT_API std::vector<float> MC_ReadFloats(std::string SoftwareElement, int Address, int Count, int SocketIndex = 0);

CONNECT_API std::vector<short> MC_ReadShorts(std::string SoftwareElement, int Address, int Count, int SocketIndex = 0);

CONNECT_API  std::vector<unsigned short> MC_ReadUShorts(std::string SoftwareElement, int Address, int Count, int SocketIndex = 0);

CONNECT_API std::vector<int> MC_ReadInts(std::string SoftwareElement, int Address, int Count, int SocketIndex = 0);
//will return error information, ERROR_NONE, ERROR_LOST...
CONNECT_API int MC_WriteFloats(std::string SoftwareElement, int Address, std::vector<float> Data, int SocketIndex = 0);

CONNECT_API int MC_WriteShorts(std::string SoftwareElement, int Address, std::vector<short> Data, int SocketIndex = 0);

CONNECT_API int MC_WriteUShorts(std::string SoftwareElement, int Address, std::vector<unsigned short> Data, int SocketIndex = 0, bool isDebug = false);
//usage like getHodtByIndex(0)
CONNECT_API	 short ModbusReadHoldingRegisters(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned short* Data, unsigned char HostIndex = 0);

//CONNECT_API   short ModbusReadCoils(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned int sHost);
CONNECT_API	short ModbusReadCoils(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned char HostIndex = 0);

//CONNECT_API  short ModbusReadDiscreteInputs(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned int sHost);
CONNECT_API short ModbusReadDiscreteInputs(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned char HostIndex);


//CONNECT_API   short ModbusReadInputRegisters(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned int sHost);
CONNECT_API   short ModbusReadInputRegisters(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned short* Data, unsigned char HostIndex = 0);
//Ð´ÏßÈ¦
CONNECT_API    short ModbusWriteSingleCoil(unsigned char SlaveHost, unsigned short SlaveAddress, bool Value, unsigned int sHost);

CONNECT_API   short ModbusWriteSingleRegister(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short Value, unsigned int sHost);
//write to 4x
CONNECT_API   short ModbusPresetMultipleRegisters(unsigned char SlaveHost, unsigned short SlaveAddress, unsigned short DataLen, unsigned char* Data, unsigned int sHost);



#ifdef __cplusplus
extern "C"
{
#endif
	//write  by gpt

	struct MSerialsInAddr {
        unsigned long S_Add;
	};

	// Define a custom struct similar to sockaddr_in
	struct MSerialsSockAddr {
		short sin_family;
		unsigned short sin_port;
		MSerialsInAddr sin_addr;
		char sin_zero[8];
	};



    class CONNECT_API ModbusTCPMaster {
    public:
        ModbusTCPMaster(const std::string& ip, int port);
        ~ModbusTCPMaster();
        // 0x1
        std::vector<unsigned short> readCoils(int address, int quantity);
        // 0x3
        std::vector<unsigned short> readHoldingRegisters(int address, int quantity);
        // 0x4
        std::vector<unsigned short> readInputRegisters(int address, int quantity);
        // 0x2
        std::vector<unsigned short> readDiscreteInputs(int address, int quantity);
        //0x5
        bool writeSingleCoil(int address, bool value);
        //0xF
        bool writeMultipleCoils(int address, const std::vector<bool>& values);
        //0x10
        bool writeMultipleRegisters(int address, const std::vector<unsigned short>& values);

        void setTryTime(int tryTime);
        bool isConnected();
        using SOCKET = __int64;
    private:
        SOCKET sockfd;
        MSerialsSockAddr serverAddr;
        void sendRequest(const std::vector<unsigned char>& request);
        std::vector<unsigned char> buildRequest(int functionCode, int address, int quantity);
        std::vector<unsigned short> sendAndReceive(const std::vector<unsigned char>& request, int expectedBytes);
        std::vector<unsigned char> sendAndReceiveChar(const std::vector<unsigned char>& request, int expectedBytes);


        bool hasConnected = false;
        int TransID = 0;
        int TryTime = 32;
        std::mutex mtx;
    };


#ifdef __cplusplus
};
#endif



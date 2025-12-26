#include "machine.h"

bool globalStop = false;
Machine::Machine() {
    CurrentCheckIndex.resize(MACHINE_CHANNEL);
    CurrentPointIndex.resize(MACHINE_CHANNEL);
    AxisX.resize(MACHINE_CHANNEL);
    AxisY.resize(MACHINE_CHANNEL);
    OffsetX.resize(MACHINE_CHANNEL);
    OffsetY.resize(MACHINE_CHANNEL);
    CurrentX.resize(MACHINE_CHANNEL);
    CurrentY.resize(MACHINE_CHANNEL);
    PLCBuffDestX.resize(MACHINE_CHANNEL);
    PLCBuffDestY.resize(MACHINE_CHANNEL);
    PLCBuffCheckResult.resize(MACHINE_CHANNEL);
    isOver.resize(MACHINE_CHANNEL);

    //bug 初始化不为0
   // ShouldCheckIndex.resize(MACHINE_CHANNEL);

    for(int i = 0; i < MACHINE_CHANNEL;i++){
       ResultInfoBuffer[i].resize(BUFFER_MAX);
    }
}

long long clock64()
{
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return duration;
}
// 获取当前时间戳（毫秒级别）
long long getCurrentTimestampMs() {
    //auto now = std::chrono::system_clock::now();
    auto now = std::chrono::high_resolution_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return timestamp;
}

// 将时间戳转换为格式化的日期时间字符串
std::string timestampToString(long long timestamp) {
    // 将毫秒级别的时间戳转换为秒级别的时间戳
    std::time_t time = timestamp / 1000;

    // 使用 std::localtime 将时间戳转换为 tm 结构
    std::tm* tm_time = std::localtime(&time);

    // 使用 std::ostringstream 格式化日期时间字符串
    std::ostringstream oss;
    oss << std::put_time(tm_time, "%Y-%m-%d %H:%M:%S");

    return oss.str();
}

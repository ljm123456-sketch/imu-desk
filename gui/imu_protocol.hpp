#pragma once
#include <QVector>
#include <array>
#include <cstdint>

// 实际使用中可将所用的IMU端口号按照以下形式设置。
inline constexpr std::array<std::uint16_t,7> imu_ports{1399,1404,1400,1401,1402,1403,1398};
inline constexpr std::array<const char*,7> imu_names{
    "左大腿","右大腿","左小腿","右小腿","左脚背","右脚背","后腰部"
};
inline constexpr int imu_packet_size = 48;

struct Sample{
    qint64 time_us{};
    int id{};
    quint64 seq{};
    QVector<double> data; // 0~2 加速度，3~5 角速度，6~8 角度，9 电量
};

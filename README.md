# IMU Desk

Linux 下的七路 IMU 实时采集工具，使用 C++17、Qt 6、QCustomPlot 和 CMake 开发。

研究生期间，我在康复机器人上位机中接入了维特智能（WitMotion）的 **新版 WT901WIFI** 无线姿态传感器，完成了实机数据接收测试。IMU Desk 将原上位机的接收、解析和绘图功能迁移到 Linux，并增加了 CSV 录制。

传感器通过 Wi-Fi 向上位机发送 UDP 数据包。IMU Desk 从中解析三轴加速度、三轴角速度、三轴姿态角和电量。设备参数和配置方法见维特智能的[新版 WT901WIFI 产品资料](https://wit-motion.yuque.com/wumwnr/docs/py7m7g4nkrlw5xcr)。

![七路 IMU 实时采集界面](docs/receiver.png)

*图中展示左小腿从静止到连续迈步时的三轴加速度、角速度和姿态角。*

## 编译运行

在 Ubuntu 24.04 的项目根目录执行以下命令。QCustomPlot 源码已包含在仓库中。

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev
cmake -S . -B build -G Ninja
cmake --build build --target imu_desk
./build/gui/imu_desk
```

## 使用

1. 将传感器设为 UDP 发送模式，目标地址填运行 IMU Desk 的主机在局域网中的 IPv4 地址。按下表设置各设备的目标端口。
2. 点击“开始接收”，再点击设备行查看三轴加速度、角速度和姿态角。点击“独立窗口”可以同时观察不同部位。
3. 点击“开始录制”，七路数据写进同一个 CSV。默认目录是 `~/IMU-Desk/recordings/`，可在录制前更改。
4. “停止录制”保存文件并继续显示实时曲线。“停止接收”会同时结束录制。

程序按 UDP 目标端口区分佩戴部位。例如，左小腿的传感器发往端口 `1400`，右小腿的发往 `1401`。下表是[本项目的端口配置](gui/imu_protocol.hpp)。

| 通道 | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 部位 | 左大腿 | 右大腿 | 左小腿 | 右小腿 | 左脚背 | 右脚背 | 后腰部 |
| UDP 端口 | 1399 | 1404 | 1400 | 1401 | 1402 | 1403 | 1398 |

## 一包数据的处理过程

1. [Panel::startListening](gui/panel.cpp) 为七个端口各启动一个接收线程，七路共用同一个接收类。
2. [UdpReceiver::readData](gui/udpreceiver.cpp) 从 UDP 报文中解析加速度、角速度、角度和电量。每包按这个顺序组成一个 `QVector<double>`，通过 `newDataReceived` 信号交给主窗口。
3. [Panel::processReceivedData](gui/panel.cpp) 更新该通道的最新值，调用 [PlotWidget::addData](gui/plot.cpp) 追加曲线点。开启录制后，同时调用 [Recorder::write](gui/recorder.cpp) 将该样本写入 CSV。

每个通道的曲线保留最近 20 秒，主窗口和独立窗口共用同一份曲线数据。主线程每 40 毫秒按需重绘，录制时逐条写入，不依赖绘图刷新频率。

CSV 每行记录接收时间、通道内序号、通道编号、三轴加速度（m/s²）、三轴角速度（°/s）、三轴角度（°）和电量（%）。时间从本次开始接收算起，单位为微秒。序号由接收程序生成。

## 第三方组件

[QCustomPlot 2.1.1](third_party/qcustomplot) 由 Emanuel Eichhammer 开发，原始许可声明及 [GPL 许可文本](third_party/qcustomplot/COPYING) 随源码保留。

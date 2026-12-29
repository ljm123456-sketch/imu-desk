#pragma once
#include "imu_protocol.hpp"
#include "recorder.hpp"
#include "ui_panel.h"
#include <QThread>
#include <QTimer>
#include <QWidget>
#include <QElapsedTimer>

class PlotWidget;

class Panel : public QWidget {
    Q_OBJECT
public:
    explicit Panel(QWidget* parent = nullptr);
    ~Panel() override;

private:
    void initTable();
    void updateTable();
    void startListening();//创建并启动七个工作线程
    void stopListening();//停止接收并回收资源
    void processReceivedData(int id, qint64 time_us, const QVector<double> &data);//接收样本
    void startRecording();//开始 CSV 录制
    void stopRecording();//停止 CSV 录制
    void showPlot();//显示独立绘图窗口
    void refresh();//更新

    Ui::Panel ui_;
    PlotWidget* plot_{};
    PlotWidget* windows_[7]{};
    Sample latest_[7]; // 
    QTimer displayTimer_, secondTimer_;
    bool dirty_{};//脏标记，是否需要刷新

    QObject* session_{}; // 接收会话对象
    QThread threads_[7];
    QString bindErrors_[7];
    QElapsedTimer start_;
    int listening_{}; // 成功绑定的端口数

    Recorder recorder_;
    QString directory_;//CSV 文件保存目录
};

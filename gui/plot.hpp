#pragma once
#include "imu_protocol.hpp"
#include <QWidget>

class QCustomPlot;

class PlotWidget : public QWidget
{
public:
    explicit PlotWidget(QWidget *parent = nullptr);
    void addData(const Sample &sample);
    void showChannel(PlotWidget *channel);
    void clear();
    void refresh(qint64 time_us);

private:
    QCustomPlot *plots_[3]; // 加速度、角速度、角度
};

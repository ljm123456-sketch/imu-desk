#include "plot.hpp"
#include <qcustomplot.h>
#include <QGridLayout>
#include <QLabel>

PlotWidget::PlotWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QGridLayout(this);
    layout->setContentsMargins(10, 0, 6, 0);
    layout->setSpacing(0);
    layout->setColumnStretch(1, 1);
    setMinimumHeight(230);
    const QString titles[] = {"加速度\nm/s²", "角速度\n°/s", "角度\n°"};
    const QString names[] = {"X轴", "Y轴", "Z轴"};
    const QColor colors[] = {QColor("#087f8c"), QColor("#356ad1"), QColor("#e0782f")};
    for(int i = 0; i < 3; ++i){
        auto* label = new QLabel(titles[i], this);
        label->setAlignment(Qt::AlignCenter);
        auto* plot = new QCustomPlot(this);
        plots_[i] = plot;
        layout->addWidget(label, i, 0);
        layout->addWidget(plot, i, 1);

        for(int axis = 0; axis < 3; ++axis){
            auto* graph = plot->addGraph();
            graph->setPen(QPen(colors[axis], 1.6));
            graph->setName(names[axis]);
        }

        plot->axisRect()->setAutoMargins(QCP::msNone);
        plot->yAxis->ticker()->setTickCount(4);
        plot->xAxis->ticker()->setTickCount(9);
        plot->xAxis->setLabelColor(QColor("#536d7d"));
        plot->axisRect()->setMargins(QMargins(54, 12, 30, i==2 ? 45 : 9));
        plot->xAxis->setTickLabels(i==2);
        if(i==2) plot->xAxis->setLabel("时间 (s)");
    }
    clear();
}

void PlotWidget::addData(const Sample &sample)
{
    double time = sample.time_us / 1000000.0;
    for(int i=0; i<3; ++i){
        plots_[0]->graph(i)->addData(time, sample.data[i]);
        plots_[1]->graph(i)->addData(time, sample.data[i+3]);
        plots_[2]->graph(i)->addData(time, sample.data[i+6]);
    }
    //曲线向前滚动，只保留最近 20 秒。
    for(auto *plot : plots_){
        for(int i=0; i<3; ++i)
            plot->graph(i)->data()->removeBefore(time - 20);
    }
}

void PlotWidget::showChannel(PlotWidget *channel)
{
    for(int i=0; i<3; ++i){
        for(int axis=0; axis<3; ++axis)
            plots_[i]->graph(axis)->setData(channel->plots_[i]->graph(axis)->data());
    }
}

void PlotWidget::clear()
{
    for(auto *plot : plots_){
        for(int i=0; i<3; ++i) plot->graph(i)->data()->clear();
        plot->xAxis->setRange(0, 20);
        plot->yAxis->setRange(-1, 1);
    }
}

void PlotWidget::refresh(qint64 time_us)
{
    double time = time_us / 1000000.0;
    for(auto *plot : plots_){
        plot->xAxis->setRange(qMax(0.0, time - 20), qMax(20.0, time));
        plot->yAxis->setRange(-1, 1);
        for(int i=0; i<3; ++i)
            plot->graph(i)->rescaleValueAxis(true);
        plot->yAxis->scaleRange(1.15, 0);
        plot->replot();
    }
}

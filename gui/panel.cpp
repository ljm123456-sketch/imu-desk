#include "panel.hpp"
#include "plot.hpp"
#include "imu_protocol.hpp"
#include "udpreceiver.hpp"
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QNetworkInterface>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QScreen>

//寻找本机IPv4地址
static QString localIPv4()
{
    for(const auto &card : QNetworkInterface::allInterfaces()){
        auto flags = card.flags();
        if((flags & QNetworkInterface::IsLoopBack) || !(flags & QNetworkInterface::IsRunning))
            continue;
        for(const auto &entry : card.addressEntries()){
            auto ip = entry.ip();
            if(ip.protocol()==QAbstractSocket::IPv4Protocol && !ip.isLoopback())
                return ip.toString();
        }
    }
    return "未获取";
}

Panel::Panel(QWidget* parent) : QWidget(parent) {
    ui_.setupUi(this);
    auto appsize = screen()->availableGeometry().size()-QSize(20,45);
    resize(size().boundedTo(appsize));
    initTable();
    auto* plotLayout = new QVBoxLayout(ui_.plotHost);
    plotLayout->setContentsMargins(0,0,0,0);
    plot_ = new PlotWidget(ui_.plotHost);
    plotLayout->addWidget(plot_);

    for(int i=0; i<7; ++i){
        windows_[i] = new PlotWidget(this);
        windows_[i]->setWindowFlag(Qt::Window);
        windows_[i]->setWindowTitle(ui_.deviceBox->itemText(i) + "  ·  IMU Desk");
        windows_[i]->resize(860,560);
    }
    plot_->showChannel(windows_[0]);

    ui_.ipLabel->setText("本机 IPv4    " + localIPv4());
    directory_ = QDir::homePath() + "/IMU-Desk/recordings";
    ui_.recordLabel->setText("录制目录    " + directory_);

    connect(ui_.table, &QTableWidget::cellClicked, this, [this](int row,int){
        ui_.deviceBox->setCurrentIndex(row);
    });
    connect(ui_.deviceBox, &QComboBox::currentIndexChanged, this, [this](int row){
        ui_.table->selectRow(row);
        plot_->showChannel(windows_[row]);
        plot_->refresh(latest_[row].time_us);
    });
    connect(ui_.windowButton, &QPushButton::clicked, this, &Panel::showPlot);
    connect(ui_.udpButton, &QPushButton::clicked, this, [this]{
        if(session_) stopListening();
        else startListening();
    });
    connect(ui_.recordButton, &QPushButton::clicked, this, &Panel::startRecording);
    connect(ui_.endRecordButton, &QPushButton::clicked, this, &Panel::stopRecording);
    connect(ui_.folderButton, &QPushButton::clicked, this, [this]{
        auto path = QFileDialog::getExistingDirectory(this, "选择录制目录",directory_);
        if(path.isEmpty()) return;
        directory_ = path;
        ui_.recordLabel->setToolTip(directory_);
        ui_.recordLabel->setText("录制目录    " + directory_);
    });
    connect(&displayTimer_, &QTimer::timeout, this, [this]{
        if(dirty_) refresh();
    });
    displayTimer_.start(40);
    connect(&secondTimer_, &QTimer::timeout, this, [this]{
        if(!session_) return;
        if(!recorder_.flush()) ui_.recordLabel->setText("录制中断    " + recorder_.error());
        dirty_ = true; 
    });
    secondTimer_.start(1000);
    refresh();
}

Panel::~Panel()
{
    stopListening();
}

//表格初始化
void Panel::initTable()
{
    ui_.table->setRowCount(7);
    auto* header = ui_.table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    ui_.table->setColumnWidth(0, 134);
    header->setMinimumSectionSize(72);
    ui_.table->verticalHeader()->setMinimumSectionSize(22);
    ui_.table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    for(int row=0; row<7; ++row){
        QString name = QString("IMU %1   %2").arg(row).arg(imu_names[row]);
        ui_.deviceBox->addItem(name);
        for(int col=0; col<ui_.table->columnCount(); ++col){
            auto* item = new QTableWidgetItem;
            item->setTextAlignment(Qt::AlignCenter);
            ui_.table->setItem(row,col,item);
        }
        ui_.table->item(row,0)->setText(name);
        ui_.table->item(row,1)->setText(QString::number(imu_ports[row]));
    }
    ui_.table->selectRow(0);
}

void Panel::startListening()
{
    if(session_) return;
    start_.start();
    
    session_ = new QObject(this);
    for(int i=0; i<7; ++i){
        bindErrors_[i].clear();
        latest_[i] = {};
        windows_[i]->clear();

        QThread *thread = &threads_[i];
        auto *receiver = new UdpReceiver(i, start_);
        receiver->moveToThread(thread);
        connect(thread, &QThread::started, receiver, &UdpReceiver::startListening);
        connect(thread, &QThread::finished, receiver, &QObject::deleteLater);
        connect(receiver, &UdpReceiver::listening, session_, [this](int id, QString error){
            if(error.isEmpty()) ++listening_;
            else bindErrors_[id] = error;
            dirty_ = true;
        });
        connect(receiver, &UdpReceiver::newDataReceived, session_,
                [this](int id, qint64 time_us, const QVector<double> &data){
            processReceivedData(id, time_us, data);
        });
        thread->start();
    }
    refresh();
}

void Panel::processReceivedData(int id, qint64 time_us, const QVector<double> &data)
{
    Sample &sample = latest_[id];
  
    if(time_us - sample.time_us > 2000000) windows_[id]->clear();

    sample.id = id;
    if(!sample.data.isEmpty()) ++sample.seq; // 第一条从 0 开始
    sample.time_us = time_us;
    sample.data = data;
    windows_[id]->addData(sample);
    dirty_ = true;

    if(recorder_.isRecording() && !recorder_.write(sample))
        ui_.recordLabel->setText("录制中断    " + recorder_.error());
}

void Panel::stopListening()
{
    if(!session_) return;
    if(recorder_.isRecording()) stopRecording();
    for(auto &thread : threads_){
        thread.requestInterruption();
        thread.quit();
    }
    for(auto &thread : threads_) thread.wait();
    delete session_;
    session_ = nullptr;
    listening_ = 0;
    refresh();
}

void Panel::startRecording()
{
    if(!listening_ || recorder_.isRecording()) return;
    if(!recorder_.start(directory_)){
        ui_.recordLabel->setText("无法录制    " + recorder_.error());
    }else{
        ui_.recordLabel->setToolTip(recorder_.fileName());
    }
    refresh();
}

void Panel::stopRecording()
{
    if(!recorder_.isRecording()) return;
    if(recorder_.stop()){
        ui_.recordLabel->setText(QString("已保存 %1 条    %2").arg(recorder_.count()).arg(recorder_.fileName()));
    }else{
        ui_.recordLabel->setText("写入失败    " + recorder_.error());
    }
    refresh();
}

void Panel::showPlot()
{
    int id = ui_.deviceBox->currentIndex();
    windows_[id]->refresh(latest_[id].time_us);
    windows_[id]->show();
    windows_[id]->raise();
}

void Panel::refresh()
{
    dirty_ = false;
    int id = ui_.deviceBox->currentIndex();
    plot_->refresh(latest_[id].time_us);
    for(int i=0; i<7; ++i){
        if(windows_[i]->isVisible()) windows_[i]->refresh(latest_[i].time_us);
    }
    updateTable();

    bool recording = recorder_.isRecording();
    if(recording){
        ui_.recordLabel->setText(QString("●  录制中    %1 条    %2")
            .arg(recorder_.count()).arg(QFileInfo(recorder_.fileName()).fileName()));
    }
    ui_.udpButton->setText(session_ ? "停止接收" : "开始接收");
    ui_.recordButton->setEnabled(listening_>0 && !recording);
    ui_.endRecordButton->setEnabled(recording);
    ui_.folderButton->setEnabled(!recording);
}

void Panel::updateTable()
{
    int online = 0;
    QStringList errors;
    qint64 now = session_ ? start_.nsecsElapsed()/1000 : 0;
    for(int row=0; row<7; ++row){
        const auto &sample = latest_[row];

        QString status = "待机";
        QColor color("#526d80");
        if(session_){
            if(!bindErrors_[row].isEmpty()){
                status = "绑定失败";
                color = QColor("#b1342f");
                errors << QString("%1 %2").arg(imu_ports[row]).arg(bindErrors_[row]);
            }else if(sample.data.isEmpty()){
                status = "等待";
            }else if(now - sample.time_us > 2000000){
                status = "离线";
                color = QColor("#ae5c19");
            }else{
                status = "在线";
                color = QColor("#087c72");
                ++online;
            }
        }
        ui_.table->item(row,2)->setText(status);
        ui_.table->item(row,2)->setForeground(color);
        if(sample.data.isEmpty()){
            for(int col=3; col<11; ++col) ui_.table->item(row,col)->setText("—");
            continue;
        }
        ui_.table->item(row,3)->setText(QString::number(sample.data[9],'f',0) + "%");
        for(int i=0; i<6; ++i)
            ui_.table->item(row,4+i)->setText(QString::number(sample.data[i],'f',2));
        ui_.table->item(row,10)->setText(QString::number(sample.seq+1));
    }

    if(session_){
        ui_.stateLabel->setText(QString("UDP    %1 / 7 在线").arg(online));
        QString message = QString("已监听 %1 个端口").arg(listening_);
        if(!errors.empty()) message += "    " + errors.join("    ");
        ui_.statusLabel->setText(message);
    }else{
        ui_.stateLabel->setText("待机");
        ui_.statusLabel->setText("点击“开始接收”监听七路 IMU，单击设备行切换曲线。");
    }
}

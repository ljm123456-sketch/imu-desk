#include "recorder.hpp"
#include <QDateTime>
#include <QDir>

bool Recorder::start(const QString& directory){
    if(isRecording()) return false;
    error_.clear();
    count_ = 0;
    QDir dir(directory);
    if(!dir.mkpath(".")){
        error_ = "无法创建录制目录 " + directory;
        return false;
    }
    auto time = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
    file_.setFileName(dir.filePath("imu_" + time + ".csv"));
    if(!file_.open(QIODevice::WriteOnly | QIODevice::NewOnly)){
        error_ = file_.errorString();
        return false;
    }
    return writeLine("time_us,seq,id,ax_m_s2,ay_m_s2,az_m_s2,gx_deg_s,gy_deg_s,gz_deg_s,"
                     "angle_x_deg,angle_y_deg,angle_z_deg,battery_pct\n");
}

bool Recorder::writeLine(const QByteArray& line){
    if(file_.write(line) == line.size()) return true;
    error_ = file_.errorString();
    file_.close();
    return false;
}

bool Recorder::write(const Sample& sample){
    if(!isRecording()) return false;
    QByteArray line = QByteArray::number(sample.time_us) + ',' +
                      QByteArray::number(sample.seq) + ',' + QByteArray::number(sample.id);
    for(double value : sample.data)
        line += ',' + QByteArray::number(value, 'g', 12);
    line += '\n';
    if(!writeLine(line)) return false;
    ++count_;
    return true;
}

bool Recorder::flush(){
    if(!isRecording() || file_.flush()) return true;
    error_ = file_.errorString();
    file_.close();
    return false;
}

bool Recorder::stop(){
    if(!flush()) return false;
    file_.close();
    return true;
}

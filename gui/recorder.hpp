#pragma once
#include "imu_protocol.hpp"
#include <QFile>

class Recorder{
public:
    bool start(const QString& directory);
    bool write(const Sample& sample);
    bool flush();
    bool stop();
    bool isRecording() const {return file_.isOpen();}
    QString fileName() const {return file_.fileName();}
    QString error() const {return error_;}
    quint64 count() const {return count_;}
private:
    bool writeLine(const QByteArray& line);
    QFile file_;
    QString error_;
    quint64 count_{};
};

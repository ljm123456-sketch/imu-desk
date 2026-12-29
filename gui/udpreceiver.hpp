#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QVector>

class QUdpSocket;

class UdpReceiver : public QObject
{
    Q_OBJECT
public:
    UdpReceiver(int id, QElapsedTimer start);

signals:
    void newDataReceived(int id, qint64 time_us, QVector<double> data);
    void listening(int id, QString error);

public slots:
    void startListening();

private:
    void readData();
    int id_;
    QElapsedTimer start_;
    QUdpSocket *udpsocket{};
};

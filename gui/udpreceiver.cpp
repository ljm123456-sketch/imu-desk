#include "udpreceiver.hpp"
#include "imu_protocol.hpp"
#include <QUdpSocket>
#include <QThread>

UdpReceiver::UdpReceiver(int id, QElapsedTimer start) : id_(id), start_(start) {}

void UdpReceiver::startListening()
{
    udpsocket = new QUdpSocket(this);
    if(!udpsocket->bind(QHostAddress::AnyIPv4, imu_ports[id_], QUdpSocket::DontShareAddress)){
        emit listening(id_, udpsocket->errorString());
        return;
    }
    connect(udpsocket, &QUdpSocket::readyRead, this, &UdpReceiver::readData);
    emit listening(id_, "");
}

static int readValue(const QByteArray &datagram, int index)
{
    unsigned char low = static_cast<unsigned char>(datagram[index]);
    unsigned char high = static_cast<unsigned char>(datagram[index+1]);
    short value = static_cast<short>((static_cast<short>(high << 8) | low));
    return value;
}

void UdpReceiver::readData()
{
    while(udpsocket->hasPendingDatagrams()){
        if(thread()->isInterruptionRequested()) return;
        QByteArray datagram;
        datagram.resize(imu_packet_size); 
        auto size = udpsocket->readDatagram(datagram.data(), datagram.size());
        if(size < 0) return;
        if(size < imu_packet_size) continue;

        qint64 time_us = start_.nsecsElapsed() / 1000;
        QVector<double> myArray(10);
        for(int i=0; i<3; ++i){
            myArray[i]   = readValue(datagram, 20+2*i) / 32768.0 * 16 * 9.80665; // g 转 m/s²
            myArray[i+3] = readValue(datagram, 26+2*i) / 32768.0 * 2000; // 角速度
            myArray[i+6] = readValue(datagram, 38+2*i) / 32768.0 * 180;  // 角度
        }
        myArray[9] = readValue(datagram, 46) / 4.20; // 电量
        
        emit newDataReceived(id_, time_us, myArray);
    }
}

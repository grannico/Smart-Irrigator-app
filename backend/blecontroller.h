#ifndef BLECONTROLLER_H
#define BLECONTROLLER_H

#include <QObject>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QLowEnergyController>
#include <QLowEnergyService>

class BleController : public QObject
{
    Q_OBJECT
public:
    explicit BleController(QObject *parent = nullptr);

    Q_INVOKABLE void startScan();
    Q_INVOKABLE void disconnectDevice();

signals:
    void dataReceived(const QString &data);
    void statusChanged(const QString &status);

private slots:
    void deviceDiscovered(const QBluetoothDeviceInfo &device);
    void scanError(QBluetoothDeviceDiscoveryAgent::Error error);
    void scanFinished();
    
    void serviceDiscovered(const QBluetoothUuid &newService);
    void serviceScanDone();
    void controllerError(QLowEnergyController::Error error);
    void deviceConnected();
    void deviceDisconnected();
    
    void serviceStateChanged(QLowEnergyService::ServiceState s);
    void updateData(const QLowEnergyCharacteristic &c, const QByteArray &value);

private:
    QBluetoothDeviceDiscoveryAgent *m_discoveryAgent;
    QLowEnergyController *m_controller;
    QLowEnergyService *m_service;
    
    bool m_foundDevice;
};

#endif // BLECONTROLLER_H

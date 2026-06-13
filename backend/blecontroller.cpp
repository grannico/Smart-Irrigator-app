#include "blecontroller.h"
#include <QDebug>

const QString SERVICE_UUID = "0000ffe0-0000-1000-8000-00805f9b34fb";
const QString CHAR_UUID = "0000ffe1-0000-1000-8000-00805f9b34fb";

BleController::BleController(QObject *parent)
    : QObject(parent), m_discoveryAgent(new QBluetoothDeviceDiscoveryAgent(this)),
      m_controller(nullptr), m_service(nullptr), m_foundDevice(false)
{
    connect(m_discoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, this, &BleController::deviceDiscovered);
    connect(m_discoveryAgent, QOverload<QBluetoothDeviceDiscoveryAgent::Error>::of(&QBluetoothDeviceDiscoveryAgent::error), this, &BleController::scanError);
    connect(m_discoveryAgent, &QBluetoothDeviceDiscoveryAgent::finished, this, &BleController::scanFinished);
}

void BleController::startScan()
{
    m_foundDevice = false;
    emit statusChanged("Scansione in corso...");
    m_discoveryAgent->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
}

void BleController::disconnectDevice()
{
    if (m_controller) {
        m_controller->disconnectFromDevice();
    }
}

void BleController::deviceDiscovered(const QBluetoothDeviceInfo &device)
{
    if (device.coreConfigurations() & QBluetoothDeviceInfo::LowEnergyCoreConfiguration) {
        if (device.serviceUuids().contains(QBluetoothUuid(SERVICE_UUID)) || device.name().startsWith("HM") || device.name().startsWith("HC") || device.name().startsWith("MLT")) {
            m_foundDevice = true;
            m_discoveryAgent->stop();
            emit statusChanged(QString("Trovato: %1. Connessione...").arg(device.name()));
            
            m_controller = QLowEnergyController::createCentral(device, this);
            connect(m_controller, &QLowEnergyController::serviceDiscovered, this, &BleController::serviceDiscovered);
            connect(m_controller, &QLowEnergyController::discoveryFinished, this, &BleController::serviceScanDone);
            connect(m_controller, static_cast<void (QLowEnergyController::*)(QLowEnergyController::Error)>(&QLowEnergyController::error), this, &BleController::controllerError);
            connect(m_controller, &QLowEnergyController::connected, this, &BleController::deviceConnected);
            connect(m_controller, &QLowEnergyController::disconnected, this, &BleController::deviceDisconnected);
            
            m_controller->connectToDevice();
        }
    }
}

void BleController::scanError(QBluetoothDeviceDiscoveryAgent::Error error)
{
    emit statusChanged(QString("Errore scan: %1").arg(error));
}

void BleController::scanFinished()
{
    if (!m_foundDevice) {
        emit statusChanged("Nessun modulo BLE trovato.");
    }
}

void BleController::deviceConnected()
{
    emit statusChanged("Connesso. Cerco servizi...");
    m_controller->discoverServices();
}

void BleController::deviceDisconnected()
{
    emit statusChanged("Disconnesso.");
    m_controller->deleteLater();
    m_controller = nullptr;
}

void BleController::controllerError(QLowEnergyController::Error error)
{
    emit statusChanged(QString("Errore connessione: %1").arg(error));
}

void BleController::serviceDiscovered(const QBluetoothUuid &newService)
{
    if (newService == QBluetoothUuid(SERVICE_UUID)) {
        qDebug() << "Servizio UART trovato.";
    }
}

void BleController::serviceScanDone()
{
    m_service = m_controller->createServiceObject(QBluetoothUuid(SERVICE_UUID), this);
    if (m_service) {
        connect(m_service, &QLowEnergyService::stateChanged, this, &BleController::serviceStateChanged);
        connect(m_service, &QLowEnergyService::characteristicChanged, this, &BleController::updateData);
        m_service->discoverDetails();
    } else {
        emit statusChanged("Servizio UART non trovato sul dispositivo.");
    }
}

void BleController::serviceStateChanged(QLowEnergyService::ServiceState s)
{
    if (s == QLowEnergyService::ServiceDiscovered) {
        QLowEnergyCharacteristic rxChar = m_service->characteristic(QBluetoothUuid(CHAR_UUID));
        if (rxChar.isValid()) {
            QLowEnergyDescriptor notification = rxChar.descriptor(QBluetoothUuid::ClientCharacteristicConfiguration);
            if (notification.isValid()) {
                m_service->writeDescriptor(notification, QByteArray::fromHex("0100"));
                emit statusChanged("Pronto a ricevere dati!");
            }
        }
    }
}

void BleController::updateData(const QLowEnergyCharacteristic &c, const QByteArray &value)
{
    if (c.uuid() == QBluetoothUuid(CHAR_UUID)) {
        emit dataReceived(QString::fromUtf8(value));
    }
}

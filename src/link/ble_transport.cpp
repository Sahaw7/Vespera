#include "ble_transport.hpp"

#include <host/ble_gap.h>

#include <cstdio>
#include <cstring>
#include <utility>

namespace
{
constexpr uint16_t SCAN_INTERVAL_MS = 300;
constexpr uint16_t SCAN_WINDOW_MS = 60;
constexpr unsigned long SCAN_DURATION_MS = 4500;
constexpr uint16_t ADVERTISE_MIN_INTERVAL_MS = 200;
constexpr uint16_t ADVERTISE_MAX_INTERVAL_MS = 300;
const BLEUUID PACKET_CHARACTERISTIC_UUID("16ce3172-7d65-4ed2-8f3c-565350455241");

BLEUUID pair_service_uuid(uint32_t pair_code)
{
    // Put the pair code in the advertised service UUID so the client can filter before connecting
    char uuid[37];
    snprintf(uuid, sizeof(uuid), "16ce3171-7d65-4ed2-8f3c-5653%08lx",
             static_cast<unsigned long>(pair_code));
    return BLEUUID(uuid);
}
}

ble_transport::ble_transport(uint32_t pair_code, int minimum_rssi, event_handler handler)
    : m_service_uuid(pair_service_uuid(pair_code)),
      m_minimum_rssi(minimum_rssi),
      m_handler(std::move(handler))
{
}

bool ble_transport::begin(ble_role role)
{
    if (!BLE.begin())
        return false;

    if (role == ble_role::KEYCHAIN_A ? setup_client() : setup_server())
        return true;

    end();
    return false;
}

void ble_transport::end()
{
    BLE.end();
}

bool ble_transport::setup_client()
{
    m_client = BLE.createClient();
    m_scan = BLE.getScan();
    if (!m_client || !m_scan)
        return false;

    m_scan.setActiveScan(false);
    m_scan.setInterval(SCAN_INTERVAL_MS);
    m_scan.setWindow(SCAN_WINDOW_MS);
    // Keep seeing a distant advertiser so it can be picked up when it gets closer
    m_scan.setFilterDuplicates(false);
    m_scan.onResult([this](const BLEAdvertisedDevice& device) { on_result(device); });
    return true;
}

bool ble_transport::setup_server()
{
    m_server = BLE.createServer();
    if (!m_server)
        return false;

    m_server.advertiseOnDisconnect(false);
    m_server.onDisconnect([this](BLEServer&, const BLEConnInfo&, uint8_t)
    {
        m_subscriber = NO_CONNECTION;
    });

    auto service = m_server.createService(m_service_uuid);
    if (!service)
        return false;

    m_local = service.createCharacteristic(
        PACKET_CHARACTERISTIC_UUID, BLEProperty::WriteNR | BLEProperty::Notify,
        BLEPermission::WriteOpen);
    if (!m_local)
        return false;

    m_local.onSubscribe([this](BLECharacteristic&, const BLEConnInfo& info, uint16_t value)
    {
        m_subscriber = value & 1 ? info.getHandle() : NO_CONNECTION;
    });
    m_local.onWrite([this](BLECharacteristic& characteristic, const BLEConnInfo& info)
    {
        size_t length;
        const auto* data = characteristic.getValue(&length);
        receive(info.getHandle(), data, length);
    });

    if (!m_server.start())
        return false;

    return setup_advertising();

}

bool ble_transport::setup_advertising()
{
    m_advertising = BLE.getAdvertising();
    if (!m_advertising)
        return false;

    m_advertising.setInterval(ADVERTISE_MIN_INTERVAL_MS, ADVERTISE_MAX_INTERVAL_MS);
    m_advertising.setScanResponse(false);
    m_advertising.addServiceUUID(m_service_uuid);
    return true;
}

uint16_t ble_transport::connection() const
{
    if (m_client)
        return m_remote && m_client.isConnected() ? m_client.getHandle() : NO_CONNECTION;
    return m_subscriber.load();
}

int ble_transport::read_rssi(uint16_t connection) const
{
    int8_t rssi;
    return ble_gap_conn_rssi(connection, &rssi) == 0 ? rssi : UNKNOWN_RSSI;
}

void ble_transport::maintain_discovery()
{
    if (m_client)
    {
        if (m_client.isConnected())
        {
            if (!m_remote)
                m_client.disconnect();
            return;
        }

        m_remote = {};
        if (!m_scan.isScanning())
            m_scan.start(SCAN_DURATION_MS);
    }
    else if (m_server && !m_server.getConnectedCount() && !m_advertising.isAdvertising())
        m_advertising.start();
}

void ble_transport::connect(const BTAddress& address)
{
    if (m_client.isConnected() || (m_scan.isScanning() && !m_scan.stop())
        || !m_client.connect(address, 2500))
        return;

    // 200 - 250 ms between connection events, 6 s supervision timeout
    m_client.updateConnParams({160, 200, 0, 600});
    const auto handle = m_client.getHandle();

    const auto service = m_client.discoverServices()
        ? m_client.getService(m_service_uuid) : BLERemoteService{};
    auto characteristic = service
        ? service.getCharacteristic(PACKET_CHARACTERISTIC_UUID) : BLERemoteCharacteristic{};
    const auto on_packet = [this, handle](BLERemoteCharacteristic&, const uint8_t* data,
                                          size_t length, BLESubscription)
    {
        receive(handle, data, length);
    };

    if (characteristic && characteristic.canWriteNoResponse() && characteristic.canNotify()
        && characteristic.subscribe(BLESubscription::Notify, on_packet))
        m_remote = characteristic;
    else
        m_client.disconnect();
}

void ble_transport::send(uint16_t connection, uint32_t packet)
{
    // Both ESP32-S3 devices use the same four-byte little-endian packet
    // The client writes without a response and the server sends a notification
    // Delivery confirmation travels as a separate application packet
    const auto* data = reinterpret_cast<const uint8_t*>(&packet);
    if (m_remote)
        m_remote.writeValue(data, sizeof(packet), false);
    else
        m_local.notify(connection, data, sizeof(packet));
}

void ble_transport::on_result(const BLEAdvertisedDevice& device)
{
    const int rssi = device.getRSSI();
    if (!device.isConnectable() || !device.isAdvertisingService(m_service_uuid)
        || rssi == UNKNOWN_RSSI || rssi < m_minimum_rssi)
        return;
    m_handler({event_type::FOUND_PEER, NO_CONNECTION, 0, device.getAddress()});
}

void ble_transport::receive(uint16_t connection, const uint8_t* data, size_t length)
{
    // Copy the packet before returning to the BLE stack because its buffer is temporary
    uint32_t packet;
    if (!data || length != sizeof(packet))
        return;
    memcpy(&packet, data, sizeof(packet));
    m_handler({event_type::PACKET, connection, packet, {}});
}

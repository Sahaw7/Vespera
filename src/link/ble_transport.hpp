#pragma once

#include "ble_role.hpp"

#include <BLE.h>
#include <atomic>
#include <functional>

class ble_transport
{
public:
    enum class event_type
    {
        FOUND_PEER,
        PACKET
    };

    struct event
    {
        event_type type;
        uint16_t connection = NO_CONNECTION;
        uint32_t packet = 0;
        BTAddress address;
    };

    using event_handler = std::function<void(const event&)>;

    ble_transport(uint32_t pair_code, int minimum_rssi, event_handler handler);

    bool begin(ble_role role);
    void end();
    uint16_t connection() const;
    int read_rssi(uint16_t connection) const;
    void maintain_discovery();
    void connect(const BTAddress& address);
    void send(uint16_t connection, uint32_t packet);

private:
    bool setup_client();
    bool setup_server();
    bool setup_advertising();

    void on_result(const BLEAdvertisedDevice& device);
    void receive(uint16_t connection, const uint8_t* data, size_t length);

public:
    static constexpr uint16_t NO_CONNECTION = 0xffff;
    static constexpr int UNKNOWN_RSSI = 127;
    static constexpr int HOST_CORE = CONFIG_BT_NIMBLE_PINNED_TO_CORE;

private:
    const BLEUUID m_service_uuid;
    const int m_minimum_rssi;
    const event_handler m_handler;

    BLEClient m_client;
    BLEScan m_scan;
    BLERemoteCharacteristic m_remote;

    BLEServer m_server;
    BLEAdvertising m_advertising;
    BLECharacteristic m_local;
    std::atomic<uint16_t> m_subscriber{NO_CONNECTION};
};

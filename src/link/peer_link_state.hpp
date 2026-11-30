#pragma once

#include "peer_link.hpp"
#include "ble_transport.hpp"

#include <Arduino.h>

#include <atomic>
#include <type_traits>

class peer_link::state
{
private:
    enum class event_type
    {
        TRANSPORT,
        SEND_HEART
    };

    struct link_event
    {
        event_type type;
        ble_transport::event radio{};
        unsigned long requested_at = 0;
    };
    static_assert(std::is_trivially_copyable_v<link_event>);

    enum app_event : uint8_t
    {
        RECEIVED_HEART = 1,
        DELIVERED = 2,
        UNDELIVERED = 4
    };

public:
    explicit state(uint32_t pair_code)
        : m_transport(pair_code, PAIR_MIN_RSSI_DBM, [this](const ble_transport::event& event)
        {
            if (event.type == ble_transport::event_type::FOUND_PEER
                || (event.packet & HEART_ID_MASK))
                post({event_type::TRANSPORT, event});
        })
    {
    }

    bool begin(ble_role role)
    {
        m_inbox = xQueueCreate(INBOX_CAPACITY, sizeof(link_event));
        if (!m_inbox)
            return false;

        const bool initialized = m_transport.begin(role);
        // Run GATT discovery on the host core, away from the display loop
        if (initialized
            && xTaskCreatePinnedToCore(run_task, "vespera_ble", 5120, this, 1, nullptr,
                                       ble_transport::HOST_CORE) == pdPASS)
        {
            Serial.println(role == ble_role::KEYCHAIN_A
                               ? "Vespera: BLE KEYCHAIN_A"
                               : "Vespera: BLE KEYCHAIN_B");
            return true;
        }

        if (initialized)
            m_transport.end();
        vQueueDelete(m_inbox);
        return false;
    }

    bool is_paired() const { return m_near.load(); }

    bool send_heart(unsigned long now)
    {
        if (m_sending.exchange(true))
            return false;

        if (post({event_type::SEND_HEART, {}, now}))
            return true;

        m_app_events.fetch_or(UNDELIVERED);
        m_sending = false;
        return false;
    }

    pair_event update()
    {
        const uint8_t events = m_app_events.exchange(0);
        pair_event result;
        result.received_heart = events & RECEIVED_HEART;
        if (events & DELIVERED)
            result.delivery = heart_delivery::DELIVERED;
        else if (events & UNDELIVERED)
            result.delivery = heart_delivery::UNDELIVERED;
        return result;
    }

private:
    static void run_task(void* context)
    {
        static_cast<state*>(context)->run();
    }

    void run()
    {
        const auto wait = pdMS_TO_TICKS(UPDATE_INTERVAL_MS);
        update_connection(millis());

        for (;;)
        {
            link_event event;
            const bool received = xQueueReceive(m_inbox, &event, wait) == pdTRUE;
            const auto& radio = event.radio;

            // An ACK already received on the old link still counts after a disconnect
            const bool queued_ack = received && event.type == event_type::TRANSPORT
                && radio.type == ble_transport::event_type::PACKET
                && radio.connection == m_connection && (radio.packet & ACK_BIT);
            if (queued_ack)
                accept(radio.packet);

            update_connection(millis());
            if (received && !queued_ack)
                handle_event(event);
            update_delivery(millis());
        }
    }

    void update_connection(unsigned long now)
    {
        const uint16_t connection = m_transport.connection();
        if (connection != m_connection)
        {
            // A new connection starts a new receive history and ends any pending delivery
            m_connection = connection;
            m_near = false;
            m_last_received = 0;
            m_last_rssi = now - UPDATE_INTERVAL_MS;
            if (m_pending_heart)
                finish_delivery(UNDELIVERED);
        }

        if (m_connection != NO_CONNECTION)
            update_rssi(now);
        else
            m_transport.maintain_discovery();
    }

    void update_rssi(unsigned long now)
    {
        if (now - m_last_rssi < UPDATE_INTERVAL_MS)
            return;

        m_last_rssi = now;
        const bool near = m_near.load();
        const int rssi = m_transport.read_rssi(m_connection);
        // Require a stronger signal to establish proximity than to keep it
        const int minimum = near ? KEEP_LINK_MIN_RSSI_DBM : PAIR_MIN_RSSI_DBM;
        if (rssi != ble_transport::UNKNOWN_RSSI && rssi >= minimum)
        {
            m_last_seen = now;
            m_near = true;
        }
        else if (near && now - m_last_seen >= LINK_LOSS_TIMEOUT_MS)
            m_near = false;
    }

    void handle_event(const link_event& event)
    {
        if (event.type == event_type::SEND_HEART)
        {
            m_sequence = (m_sequence % HEART_ID_MASK) + 1;
            m_pending_heart = m_sequence;
            m_sent_at = event.requested_at;
            m_last_tx = millis() - UPDATE_INTERVAL_MS;
            return;
        }

        const auto& radio = event.radio;
        if (radio.type == ble_transport::event_type::FOUND_PEER)
            m_transport.connect(radio.address);
        else if (radio.connection == m_connection && m_connection != NO_CONNECTION)
            accept(radio.packet);
    }

    void accept(uint32_t packet)
    {
        const uint32_t id = packet & HEART_ID_MASK;
        if (packet & ACK_BIT)
        {
            if (id == m_pending_heart)
                finish_delivery(DELIVERED);
            return;
        }

        if (id != m_last_received)
        {
            if (!m_near.load())
                return;
            m_last_received = id;
            m_app_events.fetch_or(RECEIVED_HEART);
        }

        // Confirm retries again so a lost ACK cannot cause a second love animation
        m_transport.send(m_connection, id | ACK_BIT);
    }

    void update_delivery(unsigned long now)
    {
        if (!m_pending_heart)
            return;

        if (!m_near.load() || now - m_sent_at >= HEART_DELIVERY_TIMEOUT_MS)
        {
            finish_delivery(UNDELIVERED);
            return;
        }

        if (now - m_last_tx < UPDATE_INTERVAL_MS)
            return;

        m_last_tx = now;
        m_transport.send(m_connection, m_pending_heart);
    }

    void finish_delivery(app_event event)
    {
        m_pending_heart = 0;
        m_app_events.fetch_or(event);
        m_sending = false;
    }

    bool post(const link_event& event)
    {
        return xQueueSend(m_inbox, &event, 0) == pdTRUE;
    }

private:
    static constexpr int PAIR_MIN_RSSI_DBM = -65;
    static constexpr int KEEP_LINK_MIN_RSSI_DBM = -74;
    static constexpr unsigned long UPDATE_INTERVAL_MS = 1000;
    static constexpr unsigned long LINK_LOSS_TIMEOUT_MS = 10 * UPDATE_INTERVAL_MS;
    static constexpr unsigned long HEART_DELIVERY_TIMEOUT_MS = 3 * UPDATE_INTERVAL_MS;
    static constexpr uint16_t NO_CONNECTION = ble_transport::NO_CONNECTION;
    // The high bit marks an ACK and the lower 31 bits carry a nonzero heart ID
    static constexpr uint32_t ACK_BIT = 1UL << 31;
    static constexpr uint32_t HEART_ID_MASK = ACK_BIT - 1;
    static constexpr int INBOX_CAPACITY = 12;

    ble_transport m_transport;
    QueueHandle_t m_inbox = nullptr;
    std::atomic<bool> m_near{false};
    std::atomic<bool> m_sending{false};
    std::atomic<uint8_t> m_app_events{0};
    uint16_t m_connection = NO_CONNECTION;

    unsigned long m_last_rssi = 0;
    unsigned long m_last_seen = 0;

    unsigned long m_sent_at = 0;
    unsigned long m_last_tx = 0;
    uint32_t m_sequence = 0;
    uint32_t m_pending_heart = 0;
    uint32_t m_last_received = 0;
};

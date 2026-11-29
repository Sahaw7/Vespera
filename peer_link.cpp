#include "peer_link.hpp"

#include <WiFi.h>
#include <esp_random.h>
#include <esp_wifi.h>

namespace
{
constexpr uint8_t WIFI_CHANNEL = 1;
constexpr int PAIR_MIN_RSSI_DBM = -65;
constexpr int KEEP_LINK_MIN_RSSI_DBM = -74;
constexpr unsigned long SEARCH_INTERVAL_MS = 5000;
constexpr unsigned long SEARCH_DURATION_MS = 650;
constexpr unsigned long TRANSMIT_INTERVAL_MS = 60;
constexpr unsigned long LINK_LOSS_TIMEOUT_MS = 10000;
constexpr unsigned long HEART_DELIVERY_TIMEOUT_MS = 2400;
constexpr uint16_t RADIO_WAKE_INTERVAL_MS = 450;
constexpr uint16_t IDLE_WAKE_WINDOW_MS = 90;
constexpr uint32_t SESSION_ID_LOW_BIT = 1U;
constexpr uint32_t NO_SESSION_ID = 0;
constexpr int BEACON_SIZE_BYTES = 24;
constexpr size_t INBOX_CAPACITY = 8;
constexpr TickType_t QUEUE_NO_WAIT = 0;
constexpr uint8_t BROADCAST_MAC[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
}

peer_link* peer_link::s_receiver = nullptr;

bool peer_link::begin(uint32_t pair_code)
{
    if (s_receiver)
        return false;
    m_outgoing.pair = pair_code;
    m_inbox = xQueueCreate(INBOX_CAPACITY, sizeof(reception));
    if (!m_inbox)
        return false;
    if (!WiFi.mode(WIFI_STA))
    {
        vQueueDelete(m_inbox);
        m_inbox = nullptr;
        return false;
    }
    WiFi.setAutoReconnect(false);
    // Reserve the zero identifier for broadcasts without a recipient
    m_outgoing.session = esp_random() | SESSION_ID_LOW_BIT;
    if (esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK || esp_now_init() != ESP_OK)
    {
        WiFi.mode(WIFI_OFF);
        vQueueDelete(m_inbox);
        m_inbox = nullptr;
        return false;
    }
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, BROADCAST_MAC, sizeof(BROADCAST_MAC));
    peer.channel = WIFI_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    s_receiver = this;
    if (esp_now_add_peer(&peer) != ESP_OK //
        || esp_wifi_set_ps(WIFI_PS_MIN_MODEM) != ESP_OK //
        || esp_wifi_connectionless_module_set_wake_interval(RADIO_WAKE_INTERVAL_MS) != ESP_OK //
        || esp_now_set_wake_window(IDLE_WAKE_WINDOW_MS) != ESP_OK //
        || esp_now_register_recv_cb(receive) != ESP_OK)
    {
        s_receiver = nullptr;
        esp_now_deinit();
        WiFi.mode(WIFI_OFF);
        vQueueDelete(m_inbox);
        m_inbox = nullptr;
        return false;
    }
    m_search_started = millis() - SEARCH_INTERVAL_MS;
    return true;
}

bool peer_link::send_heart(unsigned long now)
{
    if (!m_near || m_outgoing.heart != NO_HEART_ID)
        return false;
    if (++m_sequence == NO_HEART_ID)
        ++m_sequence;
    m_outgoing.heart = m_sequence;
    m_sent_at = now;
    m_last_tx = now - TRANSMIT_INTERVAL_MS;
    return true;
}

pair_event peer_link::update(unsigned long now)
{
    if (!m_inbox)
        return {};
    pair_event event;
    reception rx;
    while (xQueueReceive(m_inbox, &rx, QUEUE_NO_WAIT) == pdTRUE)
        accept(rx, now, event);

    if (m_outgoing.recipient != NO_SESSION_ID && now - m_last_seen >= LINK_LOSS_TIMEOUT_MS)
    {
        if (m_outgoing.heart != NO_HEART_ID)
            event.delivery = heart_delivery::UNDELIVERED;
        forget_peer();
    }
    if (m_outgoing.heart != NO_HEART_ID && now - m_sent_at >= HEART_DELIVERY_TIMEOUT_MS)
    {
        m_outgoing.heart = NO_HEART_ID;
        event.delivery = heart_delivery::UNDELIVERED;
        Serial.println("Vespera: no delivery confirmation");
    }
    if (now - m_search_started >= SEARCH_INTERVAL_MS)
        m_search_started = now;
    const bool active = now - m_search_started < SEARCH_DURATION_MS || m_outgoing.heart != NO_HEART_ID;
    if (active != m_listening_for_reply //
        && esp_now_set_wake_window(active ? RADIO_WAKE_INTERVAL_MS : IDLE_WAKE_WINDOW_MS) == ESP_OK)
        m_listening_for_reply = active;
    // Send several probes per search to reach the peer receive window
    if (active && now - m_last_tx >= TRANSMIT_INTERVAL_MS)
    {
        transmit(false);
        m_last_tx = now;
    }
    return event;
}

void peer_link::accept(const reception& rx, unsigned long now, pair_event& event)
{
    const beacon& p = rx.packet;
    const bool addressed = p.recipient == m_outgoing.session;
    if (!addressed && (p.reply || p.recipient != NO_SESSION_ID))
        return;
    if (rx.rssi < (m_near ? KEEP_LINK_MIN_RSSI_DBM : PAIR_MIN_RSSI_DBM))
        return;
    if (m_outgoing.recipient != NO_SESSION_ID && m_outgoing.recipient != p.session)
        return;
    // Confirm the link when a second nearby packet is addressed to this device
    if (addressed //
        && m_outgoing.recipient != NO_SESSION_ID //
        && now - m_last_seen <= SEARCH_INTERVAL_MS + SEARCH_DURATION_MS)
        m_near = true;
    if (!m_near || addressed)
        m_last_seen = now;
    m_outgoing.recipient = p.session;

    if (addressed)
    {
        if (m_outgoing.heart != NO_HEART_ID && p.ack == m_outgoing.heart)
        {
            m_outgoing.heart = NO_HEART_ID;
            event.delivery = heart_delivery::DELIVERED;
        }
        if (p.heart != NO_HEART_ID //
            && m_near //
            && (m_outgoing.ack == NO_HEART_ID || static_cast<int32_t>(p.heart - m_outgoing.ack) > 0))
        {
            m_outgoing.ack = p.heart;
            event.received_heart = true;
        }
    }
    if (!p.reply)
        transmit(true);
}

void peer_link::forget_peer()
{
    m_near = false;
    m_outgoing.recipient = NO_SESSION_ID;
    m_outgoing.heart = m_outgoing.ack = NO_HEART_ID;
}

void peer_link::transmit(bool reply)
{
    beacon packet = m_outgoing;
    packet.reply = reply;
    esp_now_send(BROADCAST_MAC, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
}

void peer_link::receive(const esp_now_recv_info_t* info, const uint8_t* data, int length)
{
    static_assert(sizeof(beacon) == BEACON_SIZE_BYTES);
    if (!s_receiver || !info || !info->rx_ctrl || length != BEACON_SIZE_BYTES)
        return;
    reception rx{};
    memcpy(&rx.packet, data, sizeof(rx.packet));
    if (rx.packet.pair != s_receiver->m_outgoing.pair //
        || rx.packet.session == NO_SESSION_ID //
        || rx.packet.session == s_receiver->m_outgoing.session)
        return;
    rx.rssi = info->rx_ctrl->rssi;
    xQueueSend(s_receiver->m_inbox, &rx, QUEUE_NO_WAIT);
}

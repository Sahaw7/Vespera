#pragma once

#include <Arduino.h>
#include <esp_now.h>

enum class heart_delivery
{
    NONE,
    DELIVERED,
    UNDELIVERED
};

struct pair_event
{
    heart_delivery delivery = heart_delivery::NONE;
    bool received_heart = false;
};

class peer_link
{
    struct beacon
    {
        // Keep fields in ESP-NOW packet order
        uint32_t pair;
        uint32_t session;
        uint32_t recipient;
        uint32_t heart;
        uint32_t ack;
        uint32_t reply;
    };

    struct reception
    {
        beacon packet;
        int rssi;
    };

public:
    bool begin(uint32_t pair_code);
    bool is_paired() const { return m_near; }
    bool send_heart(unsigned long now);
    pair_event update(unsigned long now);

private:
    void accept(const reception& rx, unsigned long now, pair_event& event);
    void forget_peer();
    void transmit(bool reply);

private:
    static void receive(const esp_now_recv_info_t* info, const uint8_t* data, int length);

private:
    QueueHandle_t m_inbox = nullptr;
    unsigned long m_last_seen = 0;
    unsigned long m_last_tx = 0;
    bool m_listening_for_reply = false;
    bool m_near = false;
    beacon m_outgoing{};
    unsigned long m_search_started = 0;
    unsigned long m_sent_at = 0;
    uint32_t m_sequence = NO_HEART_ID;

private:
    static constexpr uint32_t NO_HEART_ID = 0;
    static peer_link* s_receiver;
};

#pragma once
#include <Arduino.h>
#include <esp_now.h>

enum class HeartDelivery
{
    None,
    Delivered,
    Undelivered
};

struct PairEvent
{
    bool receivedHeart = false;
    HeartDelivery delivery = HeartDelivery::None;
};
class PeerLink
{
public:
    bool begin(uint32_t pairCode);
    PairEvent update(unsigned long now);
    bool isPaired() const { return near; }
    bool sendHeart(unsigned long now);

private:
    static PeerLink* receiver;
    static void receive(const esp_now_recv_info_t* info, const uint8_t* data, int length);
    struct Beacon
    {
        uint32_t pair, session, recipient, heart, ack, reply;
    };
    static_assert(sizeof(Beacon) == 24);
    struct Reception
    {
        Beacon packet;
        int rssi;
    };

    QueueHandle_t inbox = nullptr;
    Beacon outgoing {};
    bool ready = false, near = false;
    uint8_t strongCount = 0;
    uint32_t lastReceived = 0, sequence = 0;
    unsigned long lastStrong = 0, lastSeen = 0, sentAt = 0, lastTx = 0, searchStarted = 0;
    bool searching = false, listeningForReply = false;

    void transmit(bool reply);
    void forgetPeer();
    void accept(const Reception& rx, unsigned long now, PairEvent& event);
};

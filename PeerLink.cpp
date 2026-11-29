#include "PeerLink.hpp"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_random.h>
#include <esp_wifi.h>

namespace
{
constexpr uint8_t channel = 1;
constexpr int enterRssi = -65, stayRssi = -74;
constexpr unsigned long searchPeriod = 5000, probeDuration = 650;
constexpr unsigned long lostAfter = 15500, deliveryTimeout = 2400;
const uint8_t broadcast[] = {255, 255, 255, 255, 255, 255};

}
PeerLink* PeerLink::receiver = nullptr;

void PeerLink::transmit(bool reply)
{
    Beacon packet = outgoing;
    packet.reply = reply;
    esp_now_send(broadcast, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
}

void PeerLink::receive(const esp_now_recv_info_t* info, const uint8_t* data, int length)
{
    if (!receiver || !info || !info->rx_ctrl || length != sizeof(Beacon))
        return;
    Reception rx {};
    memcpy(&rx.packet, data, sizeof(rx.packet));
    if (rx.packet.pair != receiver->outgoing.pair || !rx.packet.session
        || rx.packet.session == receiver->outgoing.session)
        return;
    rx.rssi = info->rx_ctrl->rssi;
    xQueueSend(receiver->inbox, &rx, 0);
}

void PeerLink::forgetPeer()
{
    strongCount = 0;
    near = false;
    outgoing.recipient = outgoing.heart = outgoing.ack = lastReceived = 0;
}

void PeerLink::accept(const Reception& rx, unsigned long now, PairEvent& event)
{
    const Beacon& p = rx.packet;
    if (p.reply && p.recipient != outgoing.session)
        return;
    if (rx.rssi < (near ? stayRssi : enterRssi))
        return;
    if (outgoing.recipient && outgoing.recipient != p.session)
        return;
    outgoing.recipient = p.session;
    lastSeen = now;
    if (!near)
    {
        if (now - lastStrong > searchPeriod + probeDuration)
            strongCount = 0;
        lastStrong = now;
        if (strongCount < 2)
            ++strongCount;
        // Адресованный нам пакет подтверждает, что второй брелок нас слышит
        if (strongCount >= 2 && p.recipient == outgoing.session)
        {
            near = true;
        }
    }
    if (p.recipient == outgoing.session)
    {
        if (outgoing.heart && p.ack == outgoing.heart)
        {
            outgoing.heart = 0;
            event.delivery = HeartDelivery::Delivered;
        }
        if (p.heart && near)
        {
            if (lastReceived == 0 || static_cast<int32_t>(p.heart - lastReceived) > 0)
            {
                outgoing.ack = lastReceived = p.heart;
                event.receivedHeart = true;
            }
        }
    }
    if (!p.reply)
        transmit(true);
}

bool PeerLink::begin(uint32_t pairCode)
{
    if (receiver)
        return false;
    outgoing.pair = pairCode;
    inbox = xQueueCreate(8, sizeof(Reception));
    if (!inbox)
        return false;
    if (!WiFi.mode(WIFI_STA))
    {
        vQueueDelete(inbox);
        inbox = nullptr;
        return false;
    }
    WiFi.setAutoReconnect(false);
    outgoing.session = esp_random() | 1U;
    if (esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE) != ESP_OK || esp_now_init() != ESP_OK)
    {
        WiFi.mode(WIFI_OFF);
        vQueueDelete(inbox);
        inbox = nullptr;
        return false;
    }
    esp_now_peer_info_t peer {};
    memcpy(peer.peer_addr, broadcast, sizeof(broadcast));
    peer.channel = channel;
    peer.ifidx = WIFI_IF_STA;
    receiver = this;
    if (esp_now_add_peer(&peer) != ESP_OK || esp_wifi_set_ps(WIFI_PS_MIN_MODEM) != ESP_OK
        || esp_wifi_connectionless_module_set_wake_interval(450) != ESP_OK
        || esp_now_set_wake_window(90) != ESP_OK || esp_now_register_recv_cb(receive) != ESP_OK)
    {
        receiver = nullptr;
        esp_now_deinit();
        WiFi.mode(WIFI_OFF);
        vQueueDelete(inbox);
        inbox = nullptr;
        return false;
    }
    ready = true;
    searchStarted = millis() - searchPeriod;
    return true;
}

bool PeerLink::sendHeart(unsigned long now)
{
    if (!near || outgoing.heart)
        return false;
    if (++sequence == 0)
        ++sequence;
    outgoing.heart = sequence;
    sentAt = now;
    lastTx = now - 60;
    return true;
}

PairEvent PeerLink::update(unsigned long now)
{
    if (!ready)
        return {};
    PairEvent event;
    Reception rx;
    if (outgoing.recipient && now - lastSeen >= lostAfter)
    {
        if (outgoing.heart)
            event.delivery = HeartDelivery::Undelivered;
        forgetPeer();
    }
    while (xQueueReceive(inbox, &rx, 0) == pdTRUE)
        accept(rx, now, event);
    if (outgoing.heart && now - sentAt >= deliveryTimeout)
    {
        outgoing.heart = 0;
        event.delivery = HeartDelivery::Undelivered;
        Serial.println("Vespera: no delivery confirmation");
    }
    if (now - searchStarted >= searchPeriod)
    {
        searchStarted = now;
        searching = true;
    }
    if (now - searchStarted >= probeDuration)
        searching = false;
    const bool active = searching || outgoing.heart;
    if (active != listeningForReply)
    {
        if (esp_now_set_wake_window(active ? 450 : 90) == ESP_OK)
            listeningForReply = active;
    }
    // За один поиск отправляем несколько запросов, чтобы попасть в окно приёма пары
    if (active && now - lastTx >= 60)
    {
        transmit(false);
        lastTx = now;
    }
    return event;
}

#pragma once

#include "ble_role.hpp"

#include <stdint.h>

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
public:
    bool begin(uint32_t pair_code, ble_role role);
    bool is_paired() const;
    bool send_heart(unsigned long now);
    pair_event update();

private:
    class state;
    state* m_state = nullptr;
};

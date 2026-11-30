#include "peer_link_state.hpp"

#include <memory>
#include <new>

bool peer_link::begin(uint32_t pair_code, ble_role role)
{
    if (m_state)
        return false;

    std::unique_ptr<state> link(new (std::nothrow) state(pair_code));
    if (!link || !link->begin(role))
        return false;

    m_state = link.release();
    return true;
}

bool peer_link::is_paired() const
{
    return m_state && m_state->is_paired();
}

bool peer_link::send_heart(unsigned long now)
{
    return m_state && m_state->send_heart(now);
}

pair_event peer_link::update()
{
    return m_state ? m_state->update() : pair_event{};
}

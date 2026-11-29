#include "PairIndicator.hpp"
#include <Arduino.h>
#include <driver/gpio.h>

void PairIndicator::begin()
{
    // Высокий уровень гасит светодиод уже при включении выхода
    gpio_set_level(static_cast<gpio_num_t>(LED_BUILTIN), 1);
    pinMode(LED_BUILTIN, OUTPUT);
}
void PairIndicator::update(unsigned long now, bool paired)
{
    if (!paired)
    {
        if (flashing)
            digitalWrite(LED_BUILTIN, HIGH);
        flashing = false;
        wasPaired = false;
        return;
    }
    if (!wasPaired || now - started >= 5000)
    {
        started = now;
        flashing = true;
    }
    wasPaired = true;
    if (!flashing)
        return;
    const unsigned long age = now - started;
    digitalWrite(LED_BUILTIN, age < 100 || (age >= 220 && age < 320) ? LOW : HIGH);
    if (age >= 320)
        flashing = false;
}

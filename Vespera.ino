#include "VesperaApp.hpp"

constexpr char FIRMWARE_VERSION[] = "v1.2";
// Имя владельца этого брелка, можно указать и кириллицей
constexpr char OWNER_NAME[] = "Dmitriy Rodichev";
// При выключенном поиске брелок работает автономно
constexpr bool PAIR_SEARCH_ENABLED = true;
// Одинаковый код для двух брелков одной пары
constexpr uint32_t PAIR_CODE = 0xA734B52D;

VesperaApp app;

void setup() { app.begin(FIRMWARE_VERSION, OWNER_NAME, PAIR_SEARCH_ENABLED, PAIR_CODE); }

void loop() { app.update(); }

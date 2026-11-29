#include "vespera_app.hpp"

namespace
{
constexpr const char* FIRMWARE_VERSION = "v1.2";
// Set the keychain owner name Cyrillic is supported
constexpr const char* OWNER_NAME = "Dmitriy Rodichev";
// The keychain works independently when peer search is disabled
constexpr bool PAIR_SEARCH_ENABLED = true;
// Use the same code on both keychains in a pair
constexpr uint32_t PAIR_CODE = 0xA734B52D;

vespera_app app;
}

void setup()
{
    app.begin(FIRMWARE_VERSION, OWNER_NAME, PAIR_SEARCH_ENABLED, PAIR_CODE);
}

void loop()
{
    app.update();
}

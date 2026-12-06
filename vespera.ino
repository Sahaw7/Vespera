#include "src/app/vespera_app.hpp"

namespace
{
constexpr const char* FIRMWARE_VERSION = "v1.9";
// Set the keychain owner name using Latin letters
constexpr auto OWNER_BITMAP = owner_lettering::make("USER");

// The keychain works independently when peer search is disabled
constexpr bool PAIR_SEARCH_ENABLED = true;
// Use the same code on both keychains in a pair
// Run generate_pair_code.bat to create a new code for the pair
constexpr uint32_t PAIR_CODE = 0xA734B52D;

// Flash one keychain as KEYCHAIN_A and the other as KEYCHAIN_B
constexpr ble_role BLE_ROLE = ble_role::KEYCHAIN_A;

// ESP32-S3 supports 80, 160 and 240 MHz from the PLL
// Use 80 MHz to reduce CPU power consumption
constexpr uint32_t CPU_FREQ_MHZ = 160;

vespera_app app;
}

void setup()
{
    setCpuFrequencyMhz(CPU_FREQ_MHZ);
    app.begin(FIRMWARE_VERSION, OWNER_BITMAP, PAIR_SEARCH_ENABLED, PAIR_CODE, BLE_ROLE);
} 

void loop()
{
    app.update();
    delay(2);
}

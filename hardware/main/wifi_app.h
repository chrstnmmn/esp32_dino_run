#ifndef WIFI_APP_H
#define WIFI_APP_H

#include <stdbool.h>

// --- Configure your laptop hotspot credentials here ---
#define WIFI_SSID "EMMAN Laptop Network"
#define WIFI_PASS "02000284976"
#define RECONNECT_INTERVAL_MS 3000  // Retry probe delay (ms)

void wifi_init_sta(void);
bool wifi_is_connected(void);

#endif // WIFI_APP_H
#pragma once
#if defined(ESP_PLATFORM) || !defined(HOST_VAULT_TEST)
#error Host OS randomness is only for the standalone vault test
#endif
#include <stdlib.h>
inline void esp_fill_random(void* data, size_t count) { arc4random_buf(data, count); }

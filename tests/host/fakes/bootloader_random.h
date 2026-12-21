#pragma once
#if defined(ESP_PLATFORM) || !defined(HOST_VAULT_TEST)
#error Host-only hardware stubs
#endif
inline void bootloader_random_enable() {}
inline void bootloader_random_disable() {}

// Stand-in. With /tmp/no-router the router stops answering.
#pragma once
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
typedef void* esp_ping_handle_t;
struct ip_addr_t { uint32_t a; };
inline void ip_addr_set_ip4_u32(ip_addr_t* to, uint32_t a) { to->a = a; }
struct esp_ping_config_t { ip_addr_t target_addr; uint32_t count, interval_ms, timeout_ms; };
struct esp_ping_callbacks_t { void (*on_ping_success)(esp_ping_handle_t, void*); void (*on_ping_timeout)(esp_ping_handle_t, void*); void (*on_ping_end)(esp_ping_handle_t, void*); void* cb_args; };
#define ESP_PING_DEFAULT_CONFIG() {}
#ifndef ESP_OK
#define ESP_OK 0
#endif
enum { ESP_PING_PROF_REPLY };
inline esp_ping_callbacks_t pingBack;
inline int esp_ping_new_session(esp_ping_config_t*, esp_ping_callbacks_t* on, esp_ping_handle_t* p) { pingBack = *on; *p = nullptr; return ESP_OK; }
inline int esp_ping_start(esp_ping_handle_t p) { pingBack.on_ping_end(p, pingBack.cb_args); return ESP_OK; }
inline int esp_ping_get_profile(esp_ping_handle_t, int, void* to, uint32_t) { *(uint32_t*)to = access("/tmp/no-router", F_OK) ? 2 : 0; return ESP_OK; }
inline int esp_ping_delete_session(esp_ping_handle_t) { return ESP_OK; }

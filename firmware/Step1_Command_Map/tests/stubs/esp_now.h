#pragma once
#include <stdint.h>
#include <stddef.h>
#define ESP_OK 0
#define WIFI_IF_STA 0
struct esp_now_recv_info_t{const uint8_t*src_addr;};struct esp_now_peer_info_t{uint8_t peer_addr[6];uint8_t channel;int ifidx;bool encrypt;};static int esp_now_init(){return 0;}static int esp_now_add_peer(const esp_now_peer_info_t*){return 0;}static int esp_now_register_recv_cb(void(*)(const esp_now_recv_info_t*,const uint8_t*,int)){return 0;}static int esp_now_send(const uint8_t*,const uint8_t*,size_t){return 0;}

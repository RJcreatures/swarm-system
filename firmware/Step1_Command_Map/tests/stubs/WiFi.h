#pragma once
#include "Arduino.h"
#define WIFI_AP_STA 3
#define WIFI_STA 1
struct WiFiT {void mode(int){} void setSleep(bool){} String macAddress(){return String("12:34:56:78:90:12");}bool softAP(const char*,const char*,int){return true;}String softAPIP(){return "192.168.4.1";}};static WiFiT WiFi;

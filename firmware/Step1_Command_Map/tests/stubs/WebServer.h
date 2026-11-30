#pragma once
#include "Arduino.h"
#define HTTP_GET 1
#define HTTP_POST 2
struct WebServer{WebServer(int){}String arg(const char*){return "0";}void send(int,const char*,const String&){}void sendHeader(const char*,const char*){}void send_P(int,const char*,const char*){}template<class T>void on(const char*,int,T){}void begin(){}void handleClient(){}};

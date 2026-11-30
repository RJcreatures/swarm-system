#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string>
#include <type_traits>
#include <cstdio>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define PROGMEM
class String {std::string s; public: String(){} String(const char*v):s(v){} String(const std::string&v):s(v){} template<class T,typename std::enable_if<std::is_integral<T>::value,int>::type=0>String(T v):s(std::to_string(v)){} String(float v,int d){char b[64];snprintf(b,sizeof b,"%.*f",d,v);s=b;} unsigned length()const{return s.size();} char operator[](unsigned i)const{return s[i];} long toInt()const{return atol(s.c_str());}const char*c_str()const{return s.c_str();}bool operator==(const char*v)const{return s==v;} String&operator+=(const String&v){s+=v.s;return *this;} friend String operator+(String a,const String&b){a+=b;return a;}};
struct SerialT {void begin(int){} template<class T>void print(const T&){} template<class T>void println(const T&){} };static SerialT Serial;
static uint32_t fakeMillis=0; static uint32_t millis(){return fakeMillis;} static void delay(unsigned n){fakeMillis+=n;}static void pinMode(uint8_t,int){}static void digitalWrite(uint8_t,int){}static bool ledcAttach(uint8_t,uint32_t,uint8_t){return true;}static bool ledcWrite(uint8_t,uint32_t){return true;}

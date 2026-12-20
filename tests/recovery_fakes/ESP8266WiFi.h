#pragma once
#include <Arduino.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <cassert>
enum WiFiMode { WIFI_OFF, WIFI_STA, WIFI_AP };
enum {WL_DISCONNECTED, WL_CONNECTED};
struct IPAddress {
    uint32_t addr;
    IPAddress(unsigned a,unsigned b,unsigned c,unsigned d):addr((a<<24)|(b<<16)|(c<<8)|d){}
    bool operator!=(const IPAddress& other) const{return addr!=other.addr;}
};
struct FakeRadio {
    WiFiMode current=WIFI_OFF;
    bool persistentValue=true,serving=false,failAp=false,failApIp=false,connected=false,ip=false;
    unsigned starts=0;
    void persistent(bool v){persistentValue=v;}
    bool setAutoReconnect(bool){return true;}
    bool disconnect(bool){connected=false;ip=false;return true;}
    bool mode(WiFiMode m){assert(!serving||m==WIFI_AP);current=m;return true;}
    WiFiMode getMode(){return current;}
    bool softAPConfig(IPAddress,IPAddress,IPAddress){return true;}
    bool softAP(const char*,const char*,int,bool,int){return !failAp;}
    bool softAPdisconnect(bool){assert(!serving);return true;}
    int begin(const char* ssid,const char* pass){assert(!serving&&current==WIFI_STA&&!persistentValue);assert(std::string(ssid)=="A"&&std::string(pass)=="12345678");++starts;return WL_DISCONNECTED;}
    int status(){return connected?WL_CONNECTED:WL_DISCONNECTED;}
    IPAddress softAPIP(){return current==WIFI_AP&&!failApIp?IPAddress(192,168,4,1):IPAddress(0,0,0,0);}
    IPAddress localIP(){return ip?IPAddress(10,0,0,2):IPAddress(0,0,0,0);}
};
static FakeRadio WiFi;
struct FakeConnection {std::string in,out;size_t pos=0;bool closed=false;};
static std::shared_ptr<FakeConnection> pending;
struct WiFiClient {
    std::shared_ptr<FakeConnection> p;
    explicit operator bool() const{return bool(p);}
    int available(){return p?int(p->in.size()-p->pos):0;}
    bool connected(){return p&&!p->closed;}
    int read(uint8_t* b,size_t n){if(n>size_t(available()))n=size_t(available());std::copy_n(p->in.data()+p->pos,n,b);p->pos+=n;return int(n);}
    size_t write(const uint8_t* b,size_t n){p->out.append(reinterpret_cast<const char*>(b),n);return n;}
    void stop(){if(p)p->closed=true;}
};
struct WiFiServer {
    explicit WiFiServer(int){}
    void begin(){assert(WiFi.current==WIFI_AP);WiFi.serving=true;}
    void stop(){WiFi.serving=false;}
    WiFiClient accept(){WiFiClient c{pending};pending.reset();return c;}
};

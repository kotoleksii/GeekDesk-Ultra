#pragma once
#include <cstdint>
#include <cstddef>
static uint32_t fakeMillis=0;
inline uint32_t millis(){return fakeMillis;}
inline void delay(unsigned n){fakeMillis+=n?n:1;}

#include <cstring>
#include <vector>
#include <algorithm>
enum {FM_DIO=2};
struct FakeEsp {
    uint32_t words[128]{};
    bool failRead=false,failWrite=false,corruptWrite=false;
    unsigned writes=0;
    uint32_t realSize=4194304,configuredSize=4194304,sketch=623520,freeSpace=2500000,heap=24000;
    int flashMode=FM_DIO;bool flashConfig=true,failErase=false,failFlashWrite=false,corruptFlashWrite=false;
    unsigned flashErases=0,flashWrites=0,restarts=0;
    std::vector<uint8_t> flash=std::vector<uint8_t>(4194304,0x5a);
    uint32_t getFlashChipRealSize(){return realSize;}
    uint32_t getFlashChipSize(){return configuredSize;}
    uint32_t getSketchSize(){return sketch;}
    uint32_t getFreeSketchSpace(){return freeSpace;}
    uint32_t getFreeHeap(){return heap;}
    int getFlashChipMode(){return flashMode;}
    bool checkFlashConfig(bool){return flashConfig;}
    bool flashEraseSector(uint32_t sector){if(failErase||sector>=flash.size()/4096)return false;++flashErases;std::fill_n(flash.data()+sector*4096,4096,0xff);return true;}
    bool flashWrite(uint32_t address,const uint32_t* data,size_t n){if(failFlashWrite||address>flash.size()||n>flash.size()-address||address%4||n%4)return false;++flashWrites;std::memcpy(flash.data()+address,data,n);if(corruptFlashWrite)flash[address]^=1;return true;}
    bool flashRead(uint32_t address,uint32_t* data,size_t n){if(address>flash.size()||n>flash.size()-address||address%4||n%4)return false;std::memcpy(data,flash.data()+address,n);return true;}
    void restart(){++restarts;}
    bool rtcUserMemoryRead(uint32_t offset,uint32_t* data,size_t size){if(failRead||offset<32||offset+size/4>128||size%4)return false;std::memcpy(data,words+offset,size);return true;}
    bool rtcUserMemoryWrite(uint32_t offset,uint32_t* data,size_t size){if(failWrite||offset<32||offset+size/4>128||size%4)return false;std::memcpy(words+offset,data,size);++writes;if(corruptWrite)words[offset+1]^=1u;return true;}
};
static FakeEsp ESP;

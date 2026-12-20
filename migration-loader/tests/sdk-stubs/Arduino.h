#pragma once
#include <cstdint>
#include <cstddef>
enum { FM_DIO=2 };
struct FakeEsp {
    uint32_t realSize=4194304, configuredSize=4194304, sketch=290608, freeSpace=2800000, heap=20000;
    int mode=FM_DIO, erases=0,writes=0,reads=0;
    bool config=true;
    uint32_t getFlashChipRealSize(){return realSize;}
    uint32_t getFlashChipSize(){return configuredSize;}
    uint32_t getSketchSize(){return sketch;}
    uint32_t getFreeSketchSpace(){return freeSpace;}
    uint32_t getFreeHeap(){return heap;}
    bool checkFlashConfig(bool){return config;}
    int getFlashChipMode(){return mode;}
    bool flashEraseSector(uint32_t){++erases;return true;}
    bool flashWrite(uint32_t,const uint32_t*,size_t){++writes;return true;}
    bool flashRead(uint32_t,uint32_t*,size_t){++reads;return true;}
};
extern FakeEsp ESP;
inline void delay(int){}

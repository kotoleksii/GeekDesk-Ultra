#pragma once
#include "OtaStage.h"
#include <Arduino.h>
#include <flash_hal.h>
#include <eboot_command.h>
namespace geekdesk { namespace ota {
// Only included in a private, explicitly write-capable Recovery profile.
class EspStageBackend {
    uint32_t begin_=0,end_=0,bytes_=0;
    bool layout()const{
        return ESP.getFlashChipRealSize()==4194304u&&ESP.getFlashChipSize()==4194304u&&
            ESP.getFlashChipMode()==FM_DIO&&ESP.checkFlashConfig(true)&&
            FS_PHYS_ADDR==kStageEnd&&FS_PHYS_SIZE==1024000u&&
            uint32_t(EEPROM_start)-0x40200000u==0x3fb000u&&FS_PHYS_PAGE==256u&&FS_PHYS_BLOCK==8192u;
    }
public:
    bool plan(uint32_t n,uint32_t& start){
        begin_=end_=bytes_=0;start=0;
        if(n<kSector+8||n>kImageMax||!layout()||ESP.getFreeHeap()<12000u)return false;
        const uint32_t rounded=sectorRound(n),current=ESP.getSketchSize();
        if(!current||current>kImageMax||rounded>ESP.getFreeSketchSpace()||rounded>kStageEnd||
           sectorRound(current)>kStageEnd-rounded||rounded>kStageEnd-rounded)return false;
        begin_=start=kStageEnd-rounded;end_=kStageEnd;bytes_=n;return true;
    }
    bool authorized(uint32_t start,uint32_t n)const{
        return begin_&&start==begin_&&n==bytes_&&layout()&&ESP.getSketchSize()>0&&ESP.getSketchSize()<=kImageMax&&
            sectorRound(ESP.getSketchSize())<=begin_&&sectorRound(n)<=ESP.getFreeSketchSpace()&&end_-begin_==sectorRound(n);
    }
    bool bootMatches(const uint8_t* p){
        alignas(4) uint8_t b[512];
        for(uint32_t offset=0;offset<kSector;offset+=sizeof b){
            if(!authorized(begin_,bytes_)||!ESP.flashRead(offset,reinterpret_cast<uint32_t*>(b),sizeof b)||memcmp(b,p+offset,sizeof b))return false;
            checkpoint();
        }return true;
    }
    bool writeSector(uint32_t address,const uint8_t* data){
        return authorized(begin_,bytes_)&&address>=begin_&&address<=end_-kSector&&address%kSector==0&&data&&
            reinterpret_cast<uintptr_t>(data)%4==0&&ESP.flashEraseSector(address/kSector)&&
            ESP.flashWrite(address,reinterpret_cast<const uint32_t*>(data),kSector);
    }
    bool read(uint32_t address,uint8_t* data,size_t n){
        return authorized(begin_,bytes_)&&data&&n&&address>=begin_&&address<end_&&n<=end_-address&&
            address%4==0&&n%4==0&&reinterpret_cast<uintptr_t>(data)%4==0&&ESP.flashRead(address,reinterpret_cast<uint32_t*>(data),n);
    }
    bool arm(uint32_t start,uint32_t n){
        if(!authorized(start,n))return false;
        eboot_command c{};c.action=ACTION_COPY_RAW;c.args[0]=start;c.args[1]=0;c.args[2]=n;
        eboot_command_write(&c);eboot_command back{};
        if(eboot_command_read(&back)!=0||back.action!=ACTION_COPY_RAW||back.args[0]!=start||back.args[1]!=0||back.args[2]!=n){eboot_command_clear();return false;}
        return true;
    }
    void checkpoint(){delay(0);}
};
}}

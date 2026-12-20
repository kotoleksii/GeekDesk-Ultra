#pragma once
#include "WifiProvisioning.h"
#ifdef ARDUINO_ARCH_ESP8266
#include <LittleFS.h>
namespace geekdesk { namespace provisioning {
// Target candidate is deliberately read-only. Never mount/format here.
class WifiJournalFs {
    static const char* path(unsigned slot){return slot==0?"/gd-wifi-a.bin":"/gd-wifi-b.bin";}
public:
    bool writable()const{return false;}
    bool write(unsigned,const uint8_t (&)[kRecordSize]){return false;}
    Read read(unsigned slot,uint8_t (&bytes)[kRecordSize]){
        if(slot>1)return Read::IoError;
        if(!LittleFS.exists(path(slot)))return Read::Missing;
        File file=LittleFS.open(path(slot),"r");if(!file)return Read::IoError;
        if(file.size()!=kRecordSize){file.close();return Read::Invalid;}
        size_t n=file.read(bytes,sizeof bytes);file.close();return n==sizeof bytes?Read::Ok:Read::IoError;
    }
};
}}
#endif

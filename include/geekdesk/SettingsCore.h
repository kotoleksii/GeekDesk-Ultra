#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
namespace geekdesk {
// Alerts.in.ua UID 12 is the Zaporizhzhia oblast selection.
inline bool trustedTerritory(uint16_t uid) { return uid == 12; }
enum class Face : uint8_t { Digital=0, Weather=1, Analog=2, Modular=3, Follow=4 };
struct Settings {
    char city[65] = "Запоріжжя";
    int32_t latitude = 47838000, longitude = 35139000;
    uint16_t territory = 0; // Unconfigured, not clear.
    uint8_t dayBrightness = 80, nightBrightness = 10;
    bool nightEnabled = true, rotate = false;
    bool weatherCard = true, collegeCard = false, minuteOfSilence = true; // optional rotation cards; alerts are never optional.
    bool reduceMotion = false; // true: no pulse, no fade; persisted in flags bit 2.
    uint16_t nightStart = 1320, nightEnd = 420, rotationSeconds = 30;
    Face face = Face::Digital, nightFace = Face::Follow;
    uint8_t rotationSet = 0; // 0: legacy pair; 1: all four faces.
};
// Validate printable UTF-8, reject control codes, overlong sequences and surrogates.
inline bool validCity(const char* s, size_t cap) {
    size_t i=0; bool content=false;
    while(i<cap && s[i]) {
        uint8_t a=static_cast<uint8_t>(s[i++]); uint32_t cp=0; unsigned n=0;
        if(a<0x80) cp=a;
        else if(a>=0xc2&&a<=0xdf){cp=a&31;n=1;}
        else if(a>=0xe0&&a<=0xef){cp=a&15;n=2;}
        else if(a>=0xf0&&a<=0xf4){cp=a&7;n=3;}
        else return false;
        unsigned len=n;
        while(n--){if(i>=cap||!s[i])return false;uint8_t b=static_cast<uint8_t>(s[i++]);if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
        if((len==1&&cp<0x80)||(len==2&&cp<0x800)||(len==3&&cp<0x10000)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||cp<32||(cp>=127&&cp<=159)||(cp>=0x202a&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069))return false;
        if(cp!=32)content=true;
    }
    return i<cap&&content;
}
inline bool validSettings(const Settings& s){return validCity(s.city,sizeof(s.city))&&s.latitude>=-90000000&&s.latitude<=90000000&&s.longitude>=-180000000&&s.longitude<=180000000&&(!s.territory||trustedTerritory(s.territory))&&s.dayBrightness<=100&&s.nightBrightness<=100&&s.nightStart<1440&&s.nightEnd<1440&&(!s.nightEnabled||s.nightStart!=s.nightEnd)&&uint8_t(s.face)<=3&&uint8_t(s.nightFace)<=4&&s.rotationSet<=1&&s.rotationSeconds>=10&&s.rotationSeconds<=300;}
inline bool nightAt(const Settings& s,bool timeValid,uint16_t minute){return timeValid&&s.nightEnabled&&minute<1440&&s.nightStart!=s.nightEnd&&(s.nightStart<s.nightEnd?(minute>=s.nightStart&&minute<s.nightEnd):(minute>=s.nightStart||minute<s.nightEnd));}
inline bool sameSettings(const Settings& a,const Settings& b){return !std::strcmp(a.city,b.city)&&a.latitude==b.latitude&&a.longitude==b.longitude&&a.territory==b.territory&&a.dayBrightness==b.dayBrightness&&a.nightBrightness==b.nightBrightness&&a.nightEnabled==b.nightEnabled&&a.nightStart==b.nightStart&&a.nightEnd==b.nightEnd&&a.rotate==b.rotate&&a.rotationSeconds==b.rotationSeconds&&a.face==b.face&&a.nightFace==b.nightFace&&a.rotationSet==b.rotationSet&&a.reduceMotion==b.reduceMotion&&a.weatherCard==b.weatherCard&&a.collegeCard==b.collegeCard&&a.minuteOfSilence==b.minuteOfSilence;}
struct ChangeSet {bool weather=false,alert=false,display=false;};
enum class SaveResult {Saved,Unchanged,Invalid,Conflict,StorageError};
class SettingsStore {
public:
    virtual ~SettingsStore() {}
    // Implement atomic persistence before acknowledging a commit.
    virtual bool commit(const Settings&,uint32_t)=0;
    virtual bool writeUncertain() const {return false;}
};
class SettingsController {
public:
    const Settings& current()const{return value_;}
    uint32_t revision()const{return revision_;}
    bool restore(const Settings& s,uint32_t rev){if(!validSettings(s)||!rev)return false;value_=s;revision_=rev;return true;}
    SaveResult save(const Settings& s,uint32_t expected,SettingsStore& store,ChangeSet& changes){
        changes=ChangeSet();if(expected!=revision_||revision_==UINT32_MAX)return SaveResult::Conflict;
        if(!validSettings(s))return SaveResult::Invalid;
        // A failed readback may have left a newer record on disk. Rewrite even
        // an unchanged value to reconcile the inactive slot before acknowledging it.
        if(sameSettings(s,value_)&&!store.writeUncertain())return SaveResult::Unchanged;
        if(!store.commit(s,revision_+1))return SaveResult::StorageError;
        changes.weather=std::strcmp(s.city,value_.city)||s.latitude!=value_.latitude||s.longitude!=value_.longitude;
        changes.alert=s.territory!=value_.territory;
        changes.display=s.reduceMotion!=value_.reduceMotion||s.weatherCard!=value_.weatherCard||s.collegeCard!=value_.collegeCard||s.minuteOfSilence!=value_.minuteOfSilence||s.dayBrightness!=value_.dayBrightness||s.nightBrightness!=value_.nightBrightness||s.nightEnabled!=value_.nightEnabled||s.nightStart!=value_.nightStart||s.nightEnd!=value_.nightEnd||s.rotate!=value_.rotate||s.rotationSeconds!=value_.rotationSeconds||s.face!=value_.face||s.nightFace!=value_.nightFace||s.rotationSet!=value_.rotationSet;
        value_=s;++revision_;return SaveResult::Saved;
    }
private: Settings value_;uint32_t revision_=1;
};
} // namespace geekdesk

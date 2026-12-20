#pragma once
#include <stdint.h>
namespace geekdesk { namespace unified {
constexpr uint32_t kFlashBytes=4194304u,kConnectMs=20000u;
enum class Mode { Blocked, Recovery, NormalStart };
inline Mode select(bool privateProfile,bool unifiedProfile,bool approved,uint32_t real,uint32_t configured,bool safe){
    if(real!=kFlashBytes||configured!=kFlashBytes)return Mode::Blocked;
    if(!privateProfile)return approved?Mode::NormalStart:Mode::Blocked;
    if(!unifiedProfile)return approved?Mode::Blocked:Mode::Recovery;
    return approved&&!safe?Mode::NormalStart:Mode::Recovery;
}
enum class Connection { Waiting, Normal, Recovery };
inline Connection connection(bool connected,bool ip,uint32_t now,uint32_t start){
    if(uint32_t(now-start)>=kConnectMs)return Connection::Recovery;
    return connected&&ip?Connection::Normal:Connection::Waiting;
}
}}

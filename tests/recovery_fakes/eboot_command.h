#pragma once
#include <cstdint>
enum { ACTION_COPY_RAW=1 };
struct eboot_command { uint32_t action,args[3]; };
static eboot_command fakeEboot{};
static bool fakeEbootArmed=false,fakeEbootFail=false;
inline void eboot_command_write(eboot_command* c){fakeEboot=*c;fakeEbootArmed=true;}
inline int eboot_command_read(eboot_command* c){if(!fakeEbootArmed||fakeEbootFail)return -1;*c=fakeEboot;return 0;}
inline void eboot_command_clear(){fakeEbootArmed=false;}

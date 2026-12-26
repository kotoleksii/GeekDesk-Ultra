#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include "geekdesk/PersistentState.h"

using namespace geekdesk;
namespace {
unsigned checks = 0;
void check(bool value, const char* name) { ++checks; if (!value) { std::cerr << "FAIL: " << name << '\n'; std::exit(1); } }
void reseal(uint8_t* bytes, size_t size) {
    const uint32_t crc = persistent_state::checksumParts(bytes, 11, bytes + persistent_state::headerSize, size - persistent_state::headerSize);
    for (unsigned i = 0; i < 4; ++i) bytes[11 + i] = uint8_t(crc >> (i * 8));
}
}

int main() {
    PersistentState source;
    source.sequence = 17;
    source.revision = 9;
    source.settings.latitude = 49000000;
    source.settings.longitude = 32000000;
    std::strcpy(source.settings.city, "Київ");
    source.settings.territory = 12;
    source.warningUid = 12;
    source.warning = true;
    uint8_t bytes[persistent_state::maxRecordSize]{};
    size_t size = 0;
    check(persistent_state::encode(source, bytes, sizeof(bytes), size), "encode versioned snapshot");
    check(size == persistent_state::headerSize + 30 + std::strlen(source.settings.city), "exact record length");

    PersistentState restored;
    check(persistent_state::decode(bytes, size, restored), "decode snapshot");
    check(restored.sequence == source.sequence && restored.revision == source.revision, "sequence and revision survive");
    check(sameSettings(restored.settings, source.settings), "settings survive round trip");
    check(restored.warningUid == 12 && restored.warning, "territory warning survives round trip");

    check(!persistent_state::decode(bytes, size - 1, restored), "reject truncated snapshot");
    uint8_t damaged[persistent_state::maxRecordSize]; std::memcpy(damaged, bytes, size);
    damaged[persistent_state::headerSize + 4] ^= 1;
    check(!persistent_state::decode(damaged, size, restored), "reject checksum mismatch");
    std::memcpy(damaged, bytes, size); damaged[4] = 3;
    check(!persistent_state::decode(damaged, size, restored), "reject unknown schema version");
    std::memcpy(damaged, bytes, size); damaged[7] ^= 1;
    check(!persistent_state::decode(damaged, size, restored), "reject damaged sequence header");
    std::memcpy(damaged, bytes, size); damaged[5] ^= 1;
    check(!persistent_state::decode(damaged, size, restored), "reject damaged record length");

    std::memcpy(damaged, bytes, size); damaged[persistent_state::headerSize + 16] = 0x80; reseal(damaged, size);
    check(!persistent_state::decode(damaged, size, restored), "reject unknown setting flags");
    std::memcpy(damaged, bytes, size); damaged[size - 1] = 2; reseal(damaged, size);
    check(!persistent_state::decode(damaged, size, restored), "reject malformed warning marker");
    std::memcpy(damaged, bytes, size); damaged[4] = 1; damaged[11] = 0; damaged[12] = 0; damaged[13] = 0; damaged[14] = 0;
    check(!persistent_state::decode(damaged, size, restored), "reject checksum damage after valid schema");

    PersistentState invalid = source;
    invalid.warningUid = 13;
    check(!persistent_state::encode(invalid, bytes, sizeof(bytes), size), "reject warning for another territory");
    invalid = source; invalid.settings.territory = 564; invalid.warningUid = 564;
    check(!persistent_state::encode(invalid, bytes, sizeof(bytes), size), "reject unverified territory");
    invalid = source; invalid.sequence = 0;
    check(!persistent_state::encode(invalid, bytes, sizeof(bytes), size), "reject missing write sequence");
    invalid = source; invalid.revision = 0;
    check(!persistent_state::encode(invalid, bytes, sizeof(bytes), size), "reject missing settings revision");

    // Decode a real v1 layout (same payload except the three appended preferences).
    size_t legacySize=0;check(persistent_state::encode(source,bytes,sizeof(bytes),legacySize),"encode v2 for legacy fixture");
    const size_t insert=legacySize-6;std::memmove(bytes+insert,bytes+insert+3,3);legacySize-=3;bytes[4]=1;const auto payload=legacySize-persistent_state::headerSize;bytes[5]=uint8_t(payload);bytes[6]=uint8_t(payload>>8);reseal(bytes,legacySize);
    check(persistent_state::decode(bytes,legacySize,restored)&&sameSettings(restored.settings,source.settings)&&restored.warning,"v1 restores defaults and warning");
    source.settings.face=Face::Analog;source.settings.nightFace=Face::Modular;source.settings.rotationSet=1;
    check(persistent_state::encode(source,bytes,sizeof(bytes),size)&&persistent_state::decode(bytes,size,restored)&&sameSettings(source.settings,restored.settings)&&restored.warning,"v2 persists preferences and historical warning");
    bytes[size-6]=4;reseal(bytes,size);check(!persistent_state::decode(bytes,size,restored),"reject malformed face even with valid CRC");
    {PersistentState m=source;m.settings.reduceMotion=true;size_t n=0;PersistentState r;
     check(persistent_state::encode(m,bytes,sizeof(bytes),n)&&persistent_state::decode(bytes,n,r)&&r.settings.reduceMotion&&sameSettings(m.settings,r.settings),"reduce motion persists");
     PersistentState d=source;d.settings.reduceMotion=false;size_t n2=0;uint8_t other[256];check(persistent_state::encode(d,other,sizeof(other),n2)&&persistent_state::decode(other,n2,r)&&!r.settings.reduceMotion,"reduce motion defaults to off");
     check(!sameSettings(m.settings,d.settings),"reduce motion is part of settings equality");}
    {PersistentState m=source;m.settings.collegeCard=true;size_t n=0;PersistentState r;
     check(persistent_state::encode(m,bytes,sizeof(bytes),n)&&persistent_state::decode(bytes,n,r)&&r.settings.collegeCard,"the college card switched on survives a restart");
     m.settings.collegeCard=false;check(persistent_state::encode(m,bytes,sizeof(bytes),n)&&persistent_state::decode(bytes,n,r)&&!r.settings.collegeCard,"the college card switched off survives a restart");}
    {PersistentState m=source;m.settings.weatherCard=false;m.settings.collegeCard=false;m.settings.minuteOfSilence=false;size_t n=0;PersistentState r;
     check(persistent_state::encode(m,bytes,sizeof(bytes),n)&&persistent_state::decode(bytes,n,r)&&!r.settings.weatherCard&&!r.settings.collegeCard&&!r.settings.minuteOfSilence&&sameSettings(m.settings,r.settings),"card switches and minute of silence persist");
     PersistentState d=source;size_t n2=0;uint8_t other[256];check(persistent_state::encode(d,other,sizeof(other),n2)&&(other[persistent_state::headerSize+16]&0xfc)==0,"an untouched record leaves every new flag bit at zero");}
    std::cout << checks << " persistence checks passed\n";
    return 0;
}

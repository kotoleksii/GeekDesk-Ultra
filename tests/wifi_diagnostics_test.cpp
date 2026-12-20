#include <geekdesk/WifiDiagnostics.h>
#include <cassert>
#include <cstdio>
int main() {
    geekdesk::WifiDiagnostics d;
    assert(d.stateSeconds(5000)==0);
    d.observe(false,100); assert(d.disconnects()==0);
    assert(d.stateSeconds(1099)==0);
    assert(d.stateSeconds(1100)==1);
    d.observe(true,2000); assert(d.disconnects()==0);
    assert(d.stateSeconds(3999)==1);
    d.observe(true,4000); assert(d.stateSeconds(4000)==2);
    d.observe(false,4500); assert(d.disconnects()==1);
    d.observe(false,5500); assert(d.disconnects()==1);
    assert(d.stateSeconds(5500)==1);
    d.observe(true,6000); assert(d.disconnects()==1);
    d.observe(false,5999); assert(d.disconnects()==1);
    assert(d.stateSeconds(5999)==0);
    d.observe(false,7000); assert(d.disconnects()==2);
    assert(d.stateSeconds(7000+4294967296ULL)==4294967);
    std::puts("WifiDiagnostics: 15 checks passed");
}

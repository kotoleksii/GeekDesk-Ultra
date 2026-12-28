#include "geekdesk/BootSplash.h"
#include <iostream>
using namespace geekdesk;
static int checks=0,failures=0;
static void check(bool ok,const char* label){++checks;if(!ok){++failures;std::cout<<"FAIL: "<<label<<"\n";}else std::cout<<"PASS: "<<label<<"\n";}
static BootProgress progress(bool wifi,bool time,bool alerts,bool weather){BootProgress p;p.wifi=wifi;p.time=time;p.alerts=alerts;p.weather=weather;return p;}
int main(){
    const BootProgress all=progress(true,true,true,true);
    {BootSplash s;check(s.update(0,progress(false,false,false,false)),"the splash is shown from power-on with no progress");
     check(s.update(200,progress(true,true,true,false)),"it stays while any of the four items is missing");}
    {BootSplash s;check(s.update(100,all),"all steps done still shows the splash at first");
     check(s.update(1499,all),"the splash stays at least 1.5 s");
     check(!s.update(1500,all)&&!s.update(1700,progress(false,false,false,false)),"it ends after the hold once everything arrived and never returns");}
    {BootSplash s;s.update(0,progress(true,true,false,false));check(s.update(24999,progress(true,true,false,false))&&!s.update(25000,progress(true,true,false,false)),"a missing answer cannot keep the splash longer than 25 s");}
    {BootSplash s;check(s.update(100,all)&&s.update(1499,all)&&!s.update(1500,all),"a standing alert is not an input: the splash ends only by progress or timeout");}
    {BootSplash s;s.update(0,progress(false,false,false,false));s.skip();check(!s.update(10,progress(false,false,false,false)),"skip() ends the splash for the minute of silence");}
    std::cout<<checks<<" boot splash checks passed\n";
    return failures?1:0;
}

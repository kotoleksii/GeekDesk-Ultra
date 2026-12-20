#pragma once
#include "DisplayRenderer.h"
#ifdef ARDUINO_ARCH_ESP8266
#include <Arduino.h>
#include <TFT_eSPI.h>
namespace geekdesk {
// Candidate adapter only: verify panel rotation, wiring and byte order on hardware.
class TftSurface final : public Surface {
public:
    explicit TftSurface(TFT_eSPI& tft):tft_(tft){}
    void fill(int x,int y,int w,int h,Pixel c) override { tft_.fillRect(x,y,w,h,c); }
    void span(int x,int y,const Pixel* pixels,unsigned n) override {
        // Use RAM overload and restore caller's byte-order state.
        bool old=tft_.getSwapBytes(); tft_.setSwapBytes(true);
        tft_.pushImage(x,y,n,1,const_cast<Pixel*>(pixels));tft_.setSwapBytes(old);
        yield();
    }
private:TFT_eSPI& tft_;
};
} // namespace geekdesk
#endif

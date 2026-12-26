#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace ui {
// Approximate resting state of charge for one Li-ion cell. Charging and load shift the voltage.
inline int estimatedBatteryPercent(float volts) {
  if(!std::isfinite(volts) || volts<2.5f || volts>4.4f)return -1;
  struct Point { int mv, percent; };
  constexpr Point curve[]={{3300,0},{3500,5},{3600,10},{3700,20},{3750,30},{3800,40},
                          {3850,50},{3900,60},{4000,75},{4100,90},{4200,100}};
  const int mv=int(volts*1000+0.5f);
  if(mv<=curve[0].mv)return 0;
  for(size_t i=1;i<sizeof(curve)/sizeof(curve[0]);++i) {
    const auto& low=curve[i-1];const auto& high=curve[i];
    if(mv<=high.mv)return low.percent+(mv-low.mv)*(high.percent-low.percent)/(high.mv-low.mv);
  }
  return 100;
}
inline void batteryLabel(int percent,char (&out)[8]) {
  if(percent<0)std::snprintf(out,sizeof(out),"--");
  else std::snprintf(out,sizeof(out),"~%d%%",percent);
}

// Draw in physical pixels so the gauge fits the same corner on both orientations.
template<typename Display>
void drawBatteryIndicator(Display& display,int right,int top,int percent,uint16_t bg,
                          uint16_t muted,uint16_t normal,uint16_t low) {
  const int left=right-53;
  const uint16_t ink=percent<0?muted:(percent<=15?low:normal);
  display.fillRect(left,top-1,54,13,bg);
  display.drawRect(left,top,16,10,ink);
  display.fillRect(left+16,top+3,2,4,ink);
  if(percent>0)display.fillRect(left+2,top+2,(12*percent+99)/100,6,ink);
  char level[8];
  batteryLabel(percent,level);
  display.setTextSize(1);
  display.setTextColor(ink);
  display.drawString(level,left+22,top+1);
}
}

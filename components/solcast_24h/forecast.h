#pragma once
#include <cstdint>
#include <cmath>

namespace esphome::solcast_24h {
constexpr int N = 25;  // A local day can have 23, 24 or 25 hours.
constexpr int DAYS = 8; // Seven days starting today or tomorrow
constexpr uint32_t HOUR = 3600u;
constexpr int bounded(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
constexpr int slot(int x, int w, int count) {
  return w < 1 || !count ? -1 : bounded(((x+1)*count-1)/w,0,count-1);
}
constexpr int edge(int i, int w, int count) { return i*w/count; }

// Minutes since local midnight. A repeated hour must not undo today's switch.
struct StartDay {
  bool scheduled{}, tomorrow{};
  int threshold{18*60}, switched_on{};
  constexpr int choose(int date,int minute) {
    if (!scheduled) return tomorrow?1:0;
    if (minute>=threshold) switched_on=date;
    return switched_on==date?1:0;
  }
};

constexpr int bar_radius(int radius,int width,int height) {
  return bounded(radius,0,(width<height?width:height)/2);
}

struct Interval {
  float kw{}, low{}, high{};
  constexpr bool valid() const {
    return low>=0 && low<=kw && kw<=high && high<100000;
  }
  constexpr void add(Interval x, float factor=1) {
    kw+=factor*x.kw; low+=factor*x.low; high+=factor*x.high;
  }
};

struct Day {
  Interval hours[N]{}, energy{};
  int count{};
  bool band{};
  constexpr bool load(const Interval *samples,int n,int expected) {
    if (expected<23 || expected>N || n!=expected*2) return false;
    count=expected;
    energy={};
    band=true;
    for(int i=0;i<n;++i) {
      if (!(samples[i].kw>=0 && samples[i].kw<100000)) return false;
      if (!samples[i].valid()) band=false;
    }
    for(int i=0;i<count;++i) {
      hours[i]={};
      for(int j=0;j<2;++j) {
        auto v=samples[2*i+j];
        if (!band) v.low=v.high=v.kw;
        hours[i].add(v,0.5f);
      }
      energy.add(hours[i]);
    }
    return true;
  }
};

struct Window {
  int from{},to{};
  constexpr bool includes(int hour) const { return hour>=from && hour<to; }
};
// NOAA fractional-year approximation at local noon. Times rounded out to full hours.
// https://gml.noaa.gov/grad/solcalc/solareqns.PDF
inline Window daylight(int year,int month,int day,int utc_offset_minutes,double lat,double lon) {
  constexpr int before[]={0,31,59,90,120,151,181,212,243,273,304,334};
  if(month<1 || month>12 || !(lat>-90 && lat<90 && lon>=-180 && lon<=180)) return {0,24};
  const bool leap=(year%4==0 && (year%100!=0 || year%400==0));
  const int index=before[month-1]+day-1+(leap && month>2);
  constexpr double rad=3.141592653589793/180;
  const double g=360*rad*index/(365+leap);
  const double eq=229.18*(.000075+.001868*std::cos(g)-.032077*std::sin(g)
                          -.014615*std::cos(2*g)-.040849*std::sin(2*g));
  const double dec=.006918-.399912*std::cos(g)+.070257*std::sin(g)
                    -.006758*std::cos(2*g)+.000907*std::sin(2*g)
                    -.002697*std::cos(3*g)+.00148*std::sin(3*g);
  const double c=(std::cos(90.833*rad)-std::sin(lat*rad)*std::sin(dec))
                 /(std::cos(lat*rad)*std::cos(dec));
  if (c<=-1 || c>=1) return {0,24};
  const double noon=720+utc_offset_minutes-4*lon-eq;
  const double half=4*std::acos(c)/rad;
  return {bounded(int(std::floor((noon-half)/60)),0,23),
          bounded(int(std::ceil((noon+half)/60)),1,24)};
}

struct Chart {
  Interval values[N]{};
  uint32_t times[N]{};
  bool valid[N]{},band{true},stale{};
  int count{},ready{},peak{-1};
  float total{},ceiling{};
  constexpr void append(uint32_t t,Interval v,bool available=true) {
    if (count>=N) return;
    times[count]=t; values[count]=v; valid[count]=available;
    if(available) {
      if(peak<0 || v.kw>values[peak].kw) peak=count;
      ++ready; total+=v.kw;
    }
    ++count;
  }
  constexpr void scale() {
    float highest=0;
    for(int i=0;i<count;++i) if(valid[i]) {
      float v=band ? values[i].high : values[i].kw;
      if(v>highest) highest=v;
    }
    float step=highest<=1?.2f:highest<=3?.5f:highest<=8?1.f:highest<=20?2.f:5.f;
    ceiling=step*(1+int(highest/step));
  }
};
}  // namespace esphome::solcast_24h

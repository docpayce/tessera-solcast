#include "solcast_24h.h"
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string>

namespace esphome::solcast_24h {
namespace draw = tessera::ui;
using tessera::Font;
using tessera::Tone;
using std::string;

static string utc(uint32_t t) {
  time_t epoch=t;
  struct tm parts{};
  char buf[28]{};
  if (gmtime_r(&epoch,&parts)) strftime(buf,sizeof(buf),"%Y-%m-%dT%H:%M:%SZ",&parts);
  return buf;
}

static int date_id(uint32_t t) {
  auto x=tessera::local_time(t);
  return (x.year*100+x.month)*100+x.day;
}
// Locate the first second of the same local date, also on DST Sundays.
static uint32_t midnight(uint32_t t) {
  const int key=date_id(t);
  auto x=tessera::local_time(t);
  uint32_t guess=t-x.hour*HOUR-x.minute*60-x.second;
  if(date_id(guess)==key && date_id(guess-1)!=key) return guess;
  uint32_t lo=t-27*HOUR,hi=t;
  while(hi-lo>1) {
    auto mid=lo+(hi-lo)/2;
    if(date_id(mid)==key) hi=mid; else lo=mid;
  }
  return hi;
}

void Solcast24h::poll(uint32_t now,int first,int count,bool demo) {
  if(!now) return;
  if(checked_!=now) {
    checked_=now;
    if(now<days_[0].start || now>=days_[0].end || date_id(now)!=date_id(days_[0].start)) {
      request_=0;
      uint32_t t=midnight(now);
      // Reuse tomorrow's forecast at midnight without flashing an empty tile.
      const bool advance=days_[1].start==t;
      for(int i=0;i<DAYS;++i) {
        auto &d=days_[i];
        if(advance && i+1<DAYS && days_[i+1].start==t) {
          d=days_[i+1];
          d.retry=0;
        } else {
          d=Entry{};
          d.start=t;
          d.end=midnight(t+30*HOUR);
        }
        t=d.end;
      }
      ++revision_;
    }
  }
  if(demo) return;
  if(request_) {
    if(now>=sent_ && now-sent_<30) return;
    finish_("error");
  }
  if(now>=sent_ && now-sent_<2) return;
  for(int i=first;i<first+count;++i) {
    auto &d=days_[i];
    if(d.retry>now && d.retry-now<=900) continue;
    active_=i;
    sent_=now;
    JsonDocument req;
    req["ask"]="call_service:solcast_solar.query_forecast_data";
    req["data"]["start_date_time"]=utc(d.start);
    req["data"]["end_date_time"]=utc(d.end);
    request_=tessera::send(this,req.as<JsonObjectConst>());
    if(!request_) finish_("error");
    break;
  }
}

void Solcast24h::finish_(const char *why) {
  auto &d=days_[active_];
  d.error=why;
  d.retry=sent_+(why?120:900);
  request_=0;
  ++revision_;
  tessera::refresh();
}

void Solcast24h::on_message(JsonObjectConst m) {
  if(!request_ || (m["re"] | 0u)!=request_) return;
  if(!(m["ok"] | false)) { finish_("error"); return; }
  auto r=m["result"].as<JsonObjectConst>();
  auto main=r["expected"].as<JsonArrayConst>();
  auto low=r["low"].as<JsonArrayConst>();
  auto high=r["high"].as<JsonArrayConst>();
  auto &d=days_[active_];
  int n=int(main.size());
  if((r["start"] | 0u)!=d.start || n>2*N || n*1800u!=d.end-d.start) {
    finish_("missing"); return;
  }
  bool band=low.size()==main.size() && high.size()==main.size();
  for(int i=0;i<n;++i) {
    if(!main[i].is<float>()) { finish_("missing"); return; }
    samples_[i]={main[i].as<float>(),band && low[i].is<float>()?low[i].as<float>():-1.f,
                  band && high[i].is<float>()?high[i].as<float>():-1.f};
  }
  Day result{};
  if(!result.load(samples_,n,int((d.end-d.start)/HOUR))) { finish_("missing"); return; }
  d.data=result;
  finish_(nullptr);
}

namespace {
enum class Ink { Match, Blue, Green, Yellow, Orange, Red, Purple, Teal };
Ink ink(const string &s,Ink fallback) {
  if(s=="blue") return Ink::Blue;
  if(s=="green") return Ink::Green;
  if(s=="yellow") return Ink::Yellow;
  if(s=="orange") return Ink::Orange;
  if(s=="red") return Ink::Red;
  if(s=="purple") return Ink::Purple;
  if(s=="teal") return Ink::Teal;
  return fallback;
}
// Derive colours from Tessera's palette on every theme change.
auto pigment(Ink col) {
  switch(col) {
    case Ink::Green: return draw::color(theme::MARK_GREEN);
    case Ink::Yellow: return draw::color(theme::MARK_AMBER);
    case Ink::Orange: return lv_color_mix(draw::color(theme::MARK_AMBER),
                              draw::tone_color(Tone::ALERT,theme::ACCENT),160);
    case Ink::Red: return draw::tone_color(Tone::ALERT,theme::ACCENT);
    case Ink::Purple: return draw::color(theme::MARK_PURPLE);
    case Ink::Teal: return lv_color_mix(draw::color(theme::MARK_GREEN),
                            draw::color(theme::MARK_BLUE),144);
    default: return draw::color(theme::MARK_BLUE);
  }
}
void visible(lv_obj_t *obj,bool yes) {
  if(yes) lv_obj_clear_flag(obj,LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(obj,LV_OBJ_FLAG_HIDDEN);
}
void rect(lv_obj_t *obj,int x,int y,int w,int h) {
  visible(obj,w>0 && h>0);
  if(w<=0 || h<=0) return;
  lv_obj_set_pos(obj,x,y);
  lv_obj_set_size(obj,w,h);
}

class ForecastTile : public tessera::Tile {
 public:
  explicit ForecastTile(Solcast24h *source):src_(source) {}
  void create(const tessera::TileContext &ctx) override {
    w_=ctx.width; h_=ctx.height;
    auto opts=ctx.options;
    // The editor only allows selected read commands. Solcast's query_forecast_data
    // is unavailable there. Keep demonstration data inside the browser preview.
#if defined(__EMSCRIPTEN__)
    demo_=true;
#else
    demo_=opts["demo"] | false;
#endif
    band_=opts["band"] | true;
    daily_=string(opts["chart"] | "hourly")=="daily";
    const string mode=opts["day"] | "today";
    start_day_.scheduled=mode=="scheduled";
    start_day_.tomorrow=mode=="tomorrow";
    start_day_.threshold=60*bounded(opts["switch_hour"] | 18,0,23)
                        +bounded(opts["switch_minute"] | 0,0,59);
    normal_=ink(opts["bar_color"] | "blue",Ink::Blue);
    selected_color_=ink(opts["selected_color"] | "green",Ink::Green);
    range_color_=ink(opts["range_color"] | "match",Ink::Match);
    radius_=bounded(opts["radius"] | 2,0,24);
    count_=daily_?bounded(opts["days"] | 7,1,7):1;
    auto_=string(opts["window"] | "auto")!="fixed";
    fixed_={bounded(opts["start_hour"] | 0,0,23),bounded(opts["end_hour"] | 24,1,24)};
    auto p=ctx.parent;
    for(auto &line:grid_) line=draw::block(p,theme::LINE);
    for(auto &bar:bars_) bar=draw::block(p,theme::ACCENT);
    for(auto &mark:ranges_) mark=draw::block(p,theme::ACCENT);
    title_=draw::label(p,Font::TITLE,theme::INK);
    total_=draw::label(p,Font::TITLE,theme::INK);
    note_=draw::label(p,Font::BODY,theme::INK);
    limits_=draw::label(p,Font::BODY,theme::MUTED);
    for(auto &x:time_) x=draw::label(p,Font::BODY,theme::MUTED);
    for(auto &y:power_) y=draw::label(p,Font::BODY,theme::MUTED);
    for(auto &label:amounts_) label=draw::label(p,Font::BODY,theme::INK);
    on_tick(tessera::epoch());
  }
  void on_state(JsonObjectConst state) override {
    auto site=state["entities"]["site"]["attributes"];
    lat_=site["latitude"].isNull()?999.f:site["latitude"].as<float>();
    lon_=site["longitude"].isNull()?999.f:site["longitude"].as<float>();
    dirty_=true;
  }
  void on_tick(uint32_t now) override {
    if(now) {
      auto local=tessera::local_time(now);
      const int date=(local.year*100+local.month)*100+local.day;
      const int minute=local.hour*60+local.minute;
      const int offset=start_day_.choose(date,minute);
      if(offset!=first_) {
        first_=offset;
        selected_=-1;
        dirty_=true;
      }
      // Warm only the newly visible last day just before the switch.
      if(start_day_.scheduled && !first_ && start_day_.threshold-minute==1)
        src_->poll(now,count_,1,demo_);
    }
    src_->poll(now,first_,count_,demo_);
    if(selected_>=0 && now>=until_) {selected_=-1; dirty_=true;}
    auto start=now?src_->entry(first_).start:0u;
    if(start!=start_) {start_=start; selected_=-1; dirty_=true;}
    if(dirty_ || stamp_!=src_->revision()) paint_();
  }
  void on_theme() override { if(title_) paint_(); }
  void on_tap() override {
    const auto pt=tessera::tap_point();
    if(pt.x<left_ || pt.x>=left_+width_ || pt.y<top_ || pt.y>bottom_)
      selected_=-1;
    else selected_=slot(pt.x-left_,width_,chart_.count);
    until_=tessera::epoch()+15;
    paint_();
  }
 private:
  string number_(float v,int places=2) const {
    char buf[28];
    std::snprintf(buf,sizeof(buf),"%.*f",places,double(v));
    if(src_->text("decimal")[0]==',') for(char &ch:buf) {
      if(!ch) break;
      if(ch=='.') ch=',';
    }
    return buf;
  }
  string hour_(int h) const {
    char buf[12];
    std::snprintf(buf,sizeof(buf),"%02d",h);
    return buf;
  }
  string date_(uint32_t t) const {
    auto d=tessera::local_time(t);
    return hour_(d.day)+"."+hour_(d.month)+".";
  }
  void label_(lv_obj_t *obj,const string &s,int x,int y,int width,Font font,
              theme::Role role,bool right=false) {
    if(width<=0 || s.empty()) {visible(obj,false);return;}
    int used=std::min(width,int(draw::text_width(s,font))+2);
    draw::set_font(obj,font);
    draw::set_color(obj,role);
    draw::set_text(obj,s);
    rect(obj,x+(right?width-used:0),y,used,draw::line_height(font));
  }
  void simulate_(const Entry &d,int index) {
    example_=Day{};
    example_.count=bounded(int((d.end-d.start)/HOUR),0,N);
    example_.band=true;
    for(int i=0;i<example_.count;++i) {
      float z=(tessera::local_time(d.start+i*HOUR).hour+.5f-12.5f)/5.5f;
      float p=(1.6f+((index*5+4)%8)*.48f)*std::max(0.f,1.f-z*z);
      example_.hours[i]={p,.62f*p,1.28f*p};
      example_.energy.add(example_.hours[i]);
    }
  }
  const char *assemble_() {
    chart_=Chart{};
    chart_.band=band_;
    if(!start_) return "clock";
    const char *msg="wait";
    for(int i=first_;i<first_+count_;++i) {
      const auto &d=src_->entry(i);
      if(demo_) simulate_(d,i);
      const auto &day=demo_?example_:d.data;
      if(!demo_ && d.error) {
        msg=d.error;
        if(day.count) chart_.stale=true;
      }
      if(day.count && !day.band) chart_.band=false;
      if(daily_) {
        chart_.append(d.start,day.energy,day.count>0);
        continue;
      }
      if(!day.count) return msg;
      Window range=fixed_;
      if(auto_) {
        // Use the time offset after any overnight clock change.
        uint32_t t=d.start+12*HOUR;
        auto x=tessera::local_time(t);
        int offset=int(x.hour)*60+x.minute-int(t%86400)/60;
        if(offset>840) offset-=1440;
        if(offset< -720) offset+=1440;
        range=daylight(x.year,x.month,x.day,offset,lat_,lon_);
      }
      if(range.from>=range.to) return "window_error";
      for(int h=0;h<day.count;++h) {
        uint32_t t=d.start+h*HOUR;
        if(range.includes(tessera::local_time(t).hour)) chart_.append(t,day.hours[h]);
      }
      if(!chart_.count) return "window_error";
      chart_.total=day.energy.kw;
    }
    chart_.scale();
    return chart_.ready?nullptr:msg;
  }
  void paint_() {
    dirty_=false;
    stamp_=src_->revision();
    const char *err=assemble_();
    const auto &c=chart_;
    width_=0;
    for(auto &v:grid_) visible(v,false);
    for(auto &v:time_) visible(v,false);
    for(auto &v:power_) visible(v,false);
    for(auto &v:amounts_) visible(v,false);
    for(auto &v:bars_) visible(v,false);
    for(auto &v:ranges_) visible(v,false);
    visible(limits_,false);
    const int bh=draw::line_height(Font::BODY);
    const int th=draw::line_height(Font::TITLE);
    const int gap=std::max(2,int(draw::px(5)));
    const bool compact=h_<th+5*bh+5*gap;
    const Font big=!compact && w_>draw::px(450) && h_>draw::px(250)?Font::HEADLINE:Font::TITLE;
    const int head=draw::line_height(big);
    string title=src_->text(first_?"tomorrow":"today");
    if(daily_) title=string(src_->text("energy"))+" "+std::to_string(count_)+" "+src_->text(count_==1?"day":"days");
    if(daily_ && start_ && !demo_) {
      const auto from=date_(start_);
      const auto to=date_(src_->entry(first_+count_-1).start);
      string dates="PV "+from+(count_>1?" - "+to:"");
      if(draw::text_width(dates,Font::TITLE)<w_/2) title=dates;
    }
    if(demo_) title="DEMO "+title;
    if(c.stale) title=src_->text("stale");
    string sum;
    if(!err) sum=c.ready==c.count?number_(c.total)+" kWh":std::to_string(c.ready)+"/"+std::to_string(c.count);
    int sumw=int(draw::text_width(sum,big))+3;
    label_(title_,title,0,(head-th)/2,w_-sumw-gap,Font::TITLE,c.stale?theme::MARK_AMBER:theme::INK);
    label_(total_,sum,0,0,w_,big,theme::INK,true);
    if(err) {
      label_(note_,src_->text(err),0,(h_-bh)/2,w_,Font::BODY,theme::MUTED);
      return;
    }
    const int pick=selected_<0 || selected_>=c.count?c.peak:selected_;
    const auto &v=c.values[pick];
    const auto t=c.times[pick];
    const auto unit=daily_?" kWh":" kW";
    string stamp;
    if(daily_) stamp=date_(t);
    else {
      int h=tessera::local_time(t).hour;
      stamp=hour_(h)+"-"+hour_(h+1)+" h";
      if(pick>0 && tessera::local_time(t-HOUR).hour==h) stamp=hour_(h)+"b";
      if(tessera::local_time(t+HOUR).hour==h) stamp=hour_(h)+"a";
    }
    string note=stamp+"   "+(c.valid[pick]?number_(v.kw)+unit:src_->text("missing"));
    const bool zero=c.values[c.peak].kw==0 && selected_<0;
    if(zero) note=src_->text("none");
    else if(selected_<0) {
      string full=string(src_->text("peak"))+"   "+note;
      if(draw::text_width(full,Font::BODY)<w_/2) note=full;
    }
    const string range=c.band && c.valid[pick] && !zero ?
        "P10-P90   "+number_(v.low)+"-"+number_(v.high)+unit:"";
    bool stacked=draw::text_width(note,Font::BODY)+draw::text_width(range,Font::BODY)+3*gap>w_;
    const int lines=stacked && !compact && !range.empty()?2:1;
    const int footer=h_-lines*bh;
    label_(note_,note,0,footer,w_,Font::BODY,theme::INK);
    label_(limits_,stacked && lines==1?"":range,0,footer+(lines-1)*bh,w_,Font::BODY,theme::MUTED,!stacked);

    const string axis=number_(c.ceiling,c.ceiling==int(c.ceiling)?0:1)+unit;
    left_=w_>draw::px(270)?draw::text_width(axis,Font::BODY)+gap:0;
    width_=w_-left_-2;
    top_=head+gap+bh/2;
    bottom_=footer-bh-2*gap;
    int height=bottom_-top_;
    if(height<8 || width_<c.count*2) {width_=0;return;}
    bool values=daily_ && height>3*bh && width_/c.count>draw::text_width("99.9",Font::BODY)+gap;
    if(values) {top_+=bh; height-=bh;}
    for(int i=0;i<3;i++) {
      if(i==1 && height<3*bh) continue;
      const int y=top_+height*i/2;
      draw::set_fill(grid_[i],Tone::NORMAL,theme::LINE);
      rect(grid_[i],left_,y,width_,1);
      const string val=i==0?axis:i==1?number_(c.ceiling/2,2):"0";
      label_(power_[i],val,0,y-bh/2,left_-gap,Font::BODY,theme::MUTED,true);
    }
    int stride=1;
    const int labelw=int(draw::text_width("00",Font::BODY))+gap;
    while(stride*width_<labelw*c.count || (c.count+stride-1)/stride>14) ++stride;
    int k=0;
    for(int i=0;i<c.count;++i) {
      const auto &a=c.values[i];
      const int pos=edge(i,width_,c.count);
      const int cell=edge(i+1,width_,c.count)-pos;
      const int ink=std::max(1,std::min(cell-std::max(1,cell/5),int(draw::px(112))));
      const int x=left_+pos+(cell-ink)/2;
      const int center=left_+pos+cell/2;
      const auto local=tessera::local_time(c.times[i]);
      if(i%stride==0 && k<14) {
        string s=hour_(daily_?local.day:local.hour);
        if(daily_ && cell>draw::text_width("00.00.",Font::BODY)+gap) s=date_(c.times[i]);
        int tw=draw::text_width(s,Font::BODY)+2;
        label_(time_[k++],s,bounded(center-tw/2,left_,w_-tw),bottom_+gap,tw,Font::BODY,theme::MUTED);
      }
      if(!c.valid[i]) {
        label_(amounts_[i],"-",center-gap,bottom_-bh,3*gap,Font::BODY,theme::MUTED);
        continue;
      }
      auto scale=[&](float p){return p>0?std::max(1,int(p*height/c.ceiling+.5f)):0;};
      const int bar=scale(a.kw);
      const bool highlight=i==pick && !zero;
      const auto base=pigment(highlight?selected_color_:normal_);
      lv_obj_set_style_bg_color(bars_[i],base,0);
      lv_obj_set_style_radius(bars_[i],bar_radius(radius_,ink,bar),0);
      rect(bars_[i],x,bottom_-bar,ink,bar);
      const int hi=c.band?scale(a.high):bar,lo=c.band?scale(a.low):bar;
      if(hi>lo) {
        // A single translucent layer straddles the opaque central forecast.
        const bool match=range_color_==Ink::Match;
        const auto shade=match?lv_color_mix(base,draw::card_color(),136):pigment(range_color_);
        lv_obj_set_style_radius(ranges_[i],bar_radius(radius_,ink,hi-lo),0);
        lv_obj_set_style_bg_color(ranges_[i],shade,0);
        lv_obj_set_style_bg_opa(ranges_[i],135,0);
        rect(ranges_[i],x,bottom_-hi,ink,hi-lo);
      }
      if(values) {
        auto s=number_(a.kw,1);
        int tw=int(draw::text_width(s,Font::BODY))+2;
        if(tw<cell) label_(amounts_[i],s,center-tw/2,bottom_-hi-bh-gap/2,tw,Font::BODY,theme::INK);
      }
    }
  }
  Solcast24h *src_;
  bool demo_{},band_{true},daily_{},auto_{true},dirty_{true};
  StartDay start_day_{};
  Ink normal_{Ink::Blue},selected_color_{Ink::Green},range_color_{Ink::Match};
  int first_{},count_{1},radius_{2};
  float lat_{999},lon_{999};
  Window fixed_{0,24};
  Chart chart_{};
  Day example_{};
  lv_obj_t *bars_[N]{},*ranges_[N]{},*grid_[3]{},*time_[14]{},*power_[3]{},*amounts_[7]{};
  lv_obj_t *title_{},*total_{},*note_{},*limits_{};
  int w_{},h_{},left_{},width_{},top_{},bottom_{},selected_{-1};
  uint32_t start_{},until_{},stamp_{};
};
} // namespace
void Solcast24h::setup() {
  add_tile("forecast",[this](){return new ForecastTile(this);});
}
}  // namespace esphome::solcast_24h

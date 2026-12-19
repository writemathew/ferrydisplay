#ifndef OUT_PREFIX
#define OUT_PREFIX "out/"
#endif
#include <set>
#include "_sketch.cpp"
unsigned long sim_millis=0; int sim_keys[64]; SerialT Serial; time_t sim_now; ESPT ESP; SPIc SPI; WiFiT WiFi;
int sim_full_refreshes=0, sim_partial_refreshes=0;
static void shot(const char* name, void(*fn)()){
  display.setFullWindow(); display.firstPage();
  do{ display.fillScreen(WHT); display.setTextColor(BLK); fn(); }while(display.nextPage());
  display.save((String(OUT_PREFIX "")+name+".pbm").c_str());
}
int main(){
  setenv("TZ",TZ_PACIFIC,1); tzset();
  struct tm t={}; t.tm_year=126;t.tm_mon=10;t.tm_mday=30;t.tm_hour=17;t.tm_min=42;t.tm_isdst=0; sim_now=mktime(&t);
  for(int i=0;i<64;i++)sim_keys[i]=1;
  loadSettings(); loadConfig(); extrasInit();
#if BOARD_NATIVE
  display.flushHook = nativeMonoFlush;
#elif BOARD_TOUCH
  display.stripPainter = drawTouchStrips;
#endif
  cfgName="Kitchen"; cfgSsid="Gilmore House"; cfgPlace="Bainbridge Island"; cfgPin="4821";
  boats[0]={"Chimacum",47.6075f,-122.4300f,290,false}; boats[1]={"Tacoma",47.6110f,-122.4650f,100,false}; boats[2]={"Wenatchee",47.6230f,-122.5080f,250,true}; nBoats=3; boats[1].late=7; boats[1].eta="6:09";
  const char* tm_[]={"2026-11-30T18:05:00","2026-11-30T18:55:00","2026-11-30T19:40:00","2026-11-30T20:30:00","2026-11-30T21:20:00","2026-11-30T22:10:00","2026-11-30T23:05:00"};
  const char* vn[]={"Chimacum","Tacoma","Tacoma","Chimacum","Tacoma","Chimacum","Tacoma"};
  for(int i=0;i<7;i++){ schedA[i].time=tm_[i]; schedA[i].vessel=vn[i]; schedA[i].cars=i==0?42:i==1?118:-1; schedA[i].cancelled=i==3;
    schedB[i]=schedA[i]; schedB[i].cars=60+i*9; }
  prevA.time="2026-11-30T17:15:00"; prevA.vessel="Tacoma"; prevA.cars=-1; prevB.time="2026-11-30T17:20:00"; prevB.vessel="Chimacum"; prevB.cars=-1;
  nSchedA=nSchedB=7; schedOk=dataOk=true; for(int i=0;i<3;i++){fromSea[i]=schedA[i];fromBbi[i]=schedB[i];} nSea=nBbi=3;
  wx.nowTime="2026-11-30T17:00"; wx.temp=44.6f; wx.feels=40.2f; wx.wind=9; wx.windDir=200; wx.humidity=82; wx.pressHpa=1011; wx.pressTrend=-2.1f;
  wx.code=61; wx.hi=47; wx.lo=39; wx.rainToday=0.18f; wx.nH=12;
  int cs[]={61,61,3,2,1,0,0,0,0,0,0,0};
  for(int i=0;i<12;i++){ char b[24]; snprintf(b,24,"2026-11-30T%02d:00",(17+i)%24); wx.hTime[i]=b; wx.hTemp[i]=44-i*0.7f; wx.hPop[i]=60-i*4; wx.hCode[i]=cs[i]; }
  wx.nQ=0; wxOk=true;
  rd.nHours=4; for(int h=0;h<4;h++){ rd.hourTime[h]="x"; for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd.rain[h][j][i]= (i+h*2>4 && i+h*2<8 && j<5)?0.05f:0; rd.cloud[h][j][i]=(i>3)?80:20; rd.wind[h][j][i]=6+i*1.2f; rd.wdir[h][j][i]=190+j*4; } }
#if BOARD_NATIVE
  for(int h=0;h<4;h++) for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd.temp[h][j][i]=38+i*1.6f+(8-j)*0.8f+6*expf(-((i-7)*(i-7)+(j-5)*(j-5))/6.0f); rd.wind[h][j][i]=4+ (j<4? (4-j)*4.5f:0) + i*0.9f; rd.wdir[h][j][i]=200+j*14+i*7; }
  for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd.aqi[j][i]=22+i*5+ 70*expf(-((i-8)*(i-8)+(j-6)*(j-6))/5.0f); rd.sst[j][i]=47+j*0.6f+(i>6?1.5f:0); }
  rd2=rd; rd2Ok=true; extrasOk=true;
  { wx.nD=10; wx.aqiNow=38; const char* dd[10]={"2026-11-30","2026-12-01","2026-12-02","2026-12-03","2026-12-04","2026-12-05","2026-12-06","2026-12-07","2026-12-08","2026-12-09"};
    int cd[10]={61,3,80,2,63,61,3,1,0,61}; float hi[10]={47,44,49,46,48,45,43,42,44,46}, lo[10]={39,36,41,38,40,37,33,31,34,38}, pp[10]={70,20,85,10,90,60,15,5,0,55};
    for(int i=0;i<10;i++){ wx.dDate[i]=dd[i]; wx.dCode[i]=cd[i]; wx.dHi[i]=hi[i]; wx.dLo[i]=lo[i]; wx.dPop[i]=pp[i]; wx.dRain[i]=pp[i]/180.0f; wx.dWind[i]=8+i%4*3; wx.dGust[i]=16+i%4*5; wx.dWdir[i]=200+i*10; wx.dUv[i]=1+i%3; }
    const char* sr[3]={"7:36a","7:37a","7:38a"}; const char* ss[3]={"4:20p","4:19p","4:19p"}; float aq[3]={38,64,22};
    for(int i=0;i<3;i++){ wx.dRise[i]=sr[i]; wx.dSet[i]=ss[i]; wx.dAqi[i]=aq[i]; } } for(int h=0;h<4;h++) for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd2.rain[h][j][i]=(abs(i-6+h)<2 && j>2 && j<7)?(j==4?0.25f:0.08f):0; rd2.cloud[h][j][i]=(i<5)?85:30; }
#endif
  rdOk=true;
#if !BOARD_NATIVE
  { wx.nD=10; wx.aqiNow=38; const char* dd[10]={"2026-11-30","2026-12-01","2026-12-02","2026-12-03","2026-12-04","2026-12-05","2026-12-06","2026-12-07","2026-12-08","2026-12-09"};
    int cd[10]={61,3,80,2,63,61,3,1,0,61}; float hi[10]={47,44,49,46,48,45,43,42,44,46}, lo[10]={39,36,41,38,40,37,33,31,34,38}, pp[10]={70,20,85,10,90,60,15,5,0,55};
    for(int i=0;i<10;i++){ wx.dDate[i]=dd[i]; wx.dCode[i]=cd[i]; wx.dHi[i]=hi[i]; wx.dLo[i]=lo[i]; wx.dPop[i]=pp[i]; wx.dRain[i]=pp[i]/180.0f; wx.dWind[i]=8+i%4*3; wx.dGust[i]=16+i%4*5; wx.dWdir[i]=200+i*10; wx.dUv[i]=1+i%3; }
    const char* sr[3]={"7:36a","7:37a","7:38a"}; const char* ss[3]={"4:20p","4:19p","4:19p"}; float aq[3]={38,64,22};
    for(int i=0;i<3;i++){ wx.dRise[i]=sr[i]; wx.dSet[i]=ss[i]; wx.dAqi[i]=aq[i]; }
    for(int h=0;h<4;h++) for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd.temp[h][j][i]=38+i*1.6f+(8-j)*0.8f; rd.wind[h][j][i]=4+(j<4?(4-j)*4.5f:0)+i*0.9f; rd.wdir[h][j][i]=200+j*14+i*7; }
    rd2=rd; rd2Ok=true; for(int h=0;h<4;h++) for(int j=0;j<RGY;j++)for(int i=0;i<RGX;i++){ rd2.rain[h][j][i]=(abs(i-6+h)<2 && j>2 && j<7)?0.25f:0; rd2.cloud[h][j][i]=(i<5)?85:30; } }
#endif="A steady day for conversations that matter at home"; hs.keywords="Patience, warmth"; hs.love=80; hs.career=60; hs.health=70; hs.money=40;
  hs.luckyNumber="7"; hs.luckyColor="Teal"; hs.luckyTime="6 PM"; hs.moonPhase=""; hsOk=true;
  tides[0]={0,0,'L'}; long d0=daysFromCivil(2026,11,30)*86400L;
  long ts[]={d0+1*3600+20*60,d0+7*3600+35*60,d0+13*3600+50*60,d0+20*3600+5*60,d0+86400+2*3600+12*60,d0+86400+8*3600+20*60,d0+86400+14*3600+31*60}; float tv[]={1.2f,10.8f,-0.4f,9.9f,1.6f,11.1f,-0.8f}; char tt[]={'L','H','L','H','L','H','L'};
  for(int i=0;i<7;i++)tides[i]={(time_t)ts[i],tv[i],tt[i]}; nTides=7; tideOk=true;
  nCal=0; addCal(d0+18*3600+30*60,false,"Kate - dinner at Hitchcock"); addCal(d0+86400+9*3600,false,"Dentist"); addCal(d0+2*86400,true,"Ferry maintenance day"); calOk=true;
  struct{const char*n;void(*f)();} pg[]={{"1_ferry",drawFerryB},{"2_sched",drawScheduleA},{"3_weather",drawWeatherA},{"4_radar",drawRadarA},{"5_cal",drawCalendarA},{"6_horo",drawHoroscopeA},{"7_tides",drawTidesA},{"8_mgr",drawPageManager}};
  cfgDark=1; for(auto&p:pg)shot(p.n,p.f);
#if !BOARD_NATIVE
  { // e-paper catch-up (2026-12-09)
    fcView=1; shot("e_forecast3",drawWeatherA); fcView=0;
    long dsel=daysFromCivil(2026,11,30); calSel=dsel+1; shot("e_cal_day",drawCalendarA); navInside=true; page=4; shot("i_cal_day",drawCalendarA); page=10; quoteSwapDay=-1; shot("i_quote",drawQuote); navInside=false; page=0; calSel=-1;
    { // ferry: boats everywhere, departures, route views, names, a card
      VBoat sb[]={{"ed-king",47.813445f,-122.385797f,107.0f,-1,"",true,"Puyallup"},{"ed-king",47.804878f,-122.454267f,294.0f,6,"6:21",false,"Spokane"},
        {"sea-bi",47.6075f,-122.4300f,290,-1,"",false,"Chimacum"},{"sea-bi",47.6110f,-122.4650f,100,7,"6:09",false,"Tacoma"},{"sea-bi",47.6230f,-122.5080f,250,-1,"",true,"Wenatchee"},
        {"f-v-s",47.523195f,-122.39689f,94.0f,-1,"",true,"Issaquah"},{"f-v-s",47.515097f,-122.473015f,71.0f,4,"6:30",false,"Cathlamet"},{"f-v-s",47.512712f,-122.490135f,231.0f,-1,"",true,"Kittitas"},
        {"ana-sj",48.50757f,-122.677383f,204.0f,-1,"",true,"Yakima"},{"ana-sj",48.547932f,-122.92993f,43.0f,-1,"",false,"Samish"},{"ana-sj",48.536268f,-123.013335f,221.0f,-1,"",true,"Chelan"},
        {"pd-tal",47.306442f,-122.514165f,172.0f,-1,"",true,"Chetzemoka"}};
      nAllB=0; for(auto&b:sb) allB[nAllB++]=b;
      auto td=[&](int id,const char* t0,const char* t1,const char* t2){ const char* t[3]={t0,t1,t2}; ntdep[id]=3; tdepMs[id]=1; for(int i=0;i<3;i++){ tdep[id][i].time=t[i]; tdep[id][i].dests=""; tdep[id][i].cars=40+i*30; tdep[id][i].cxl=false; } };
      td(8,"2026-11-30T17:55:00","2026-11-30T18:40:00","2026-11-30T19:30:00"); td(12,"2026-11-30T18:20:00","2026-11-30T19:05:00","2026-11-30T19:55:00");
      td(9,"2026-11-30T17:45:00","2026-11-30T18:30:00","2026-11-30T19:15:00"); td(22,"2026-11-30T17:58:00","2026-11-30T18:50:00","2026-11-30T19:35:00"); td(20,"2026-11-30T18:10:00","2026-11-30T18:55:00","2026-11-30T19:40:00");
      td(1,"2026-11-30T18:25:00","2026-11-30T20:05:00","2026-11-30T21:30:00"); td(13,"2026-11-30T18:15:00","2026-11-30T19:50:00","2026-11-30T22:10:00"); td(18,"2026-11-30T18:40:00","2026-11-30T20:30:00","2026-11-30T21:45:00");
      td(16,"2026-11-30T18:05:00","2026-11-30T18:55:00","2026-11-30T19:45:00"); td(21,"2026-11-30T18:30:00","2026-11-30T19:20:00","2026-11-30T20:10:00");
      fView=4; shot("e_ferry_names",drawFerryB);
      int rv[]={3,6,0,7,5,1,2}; const char* rn[]={"e_route_edking","e_route_fvs","e_route_anasj","e_route_pdtal","e_route_seabr","e_route_ptcou","e_route_mukcl"};
      for(int i=0;i<7;i++){ fView=rv[i]; shot(rn[i],drawFerryB); }
      fView=4; boatCard=0; shot("e_card_tacoma",drawFerryB); boatCard=20; shot("e_card_tillikum",drawFerryB); boatCard=-1;
      cfgDark=0; fView=3; shot("e_route_edking_light",drawFerryB); fView=4; cfgDark=1;
      noWifiIcon=true; shot("w_splash",drawSplashA); shot("w_welcome",drawWelcomeA); noWifiIcon=false;
      wifiUpUI=false; wifiLostAt=sim_now-900; shot("w_wifi_off",drawWeatherA); shot("w_wifi_warn",[](){ drawFerryB(); drawWifiWarnA(); }); wifiUpUI=true;
      updAvail=true; updLatest="1.12.0"; shot("w_update",[](){ drawFerryB(); drawUpdPromptA(); }); updAvail=false;
      { const char* t[][2]={{"1.12.0","1.11.0-beta.5"},{"1.11.0","1.11.0-beta.5"},{"1.11.0-beta.10","1.11.0-beta.9"},{"1.11.0-beta.5","1.11.0"},{"1.11.0","1.11.0"},{"1.9.2","1.10.0"},{"2.0.0-rc.1","2.0.0-beta.3"}};
        for (auto& x: t) printf("verCmp %s %s = %d\n", x[0], x[1], verCmp(x[0], x[1])); }
      const char* mn[6]={"e_map_rain","e_map_temp","e_map_wind","e_map_rain_wide","e_map_temp_wide","e_map_wind_wide"};
      for(int k=0;k<6;k++){ rainZoom=k/3; rainLayer=k%3; shot(mn[k],drawRadarA); } rainZoom=0; rainLayer=0;
      // inside a page (2026-12-14): black header with the keys
      navInside=true; page=0; fView=3; shot("i_ferry_route",drawFerryB); fView=4; shot("i_ferry",drawFerryB);
      boatCard=0; shot("i_card",drawFerryB); boatCard=-1;
      page=1; shot("i_sailings",drawScheduleA); page=2; fcView=1; shot("i_forecast3",drawWeatherA); fcView=0;
      page=3; rainLayer=1; shot("i_map_temp",drawRadarA); rainLayer=0; page=5; shot("i_today",drawHoroscopeA);
      // every inside view, for the tour
      { int rv[]={4,5,6,7,0,1,2,3}; const char* rn[]={"seabi","seabr","fvs","pdtal","anasj","ptcou","mukcl","edking"};
        page=0; for(int i=0;i<8;i++){ fView=rv[i]; shot((String("i_r_")+rn[i]).c_str(),drawFerryB); } fView=4;
        const char* mn2[6]={"i_m_rain","i_m_temp","i_m_wind","i_m_rainwide","i_m_tempwide","i_m_windwide"};
        page=3; for(int k=0;k<6;k++){ rainZoom=k/3; rainLayer=k%3; shot(mn2[k],drawRadarA); } rainZoom=0; rainLayer=0;
        page=2; fcView=0; shot("i_weather",drawWeatherA);
        page=4; long t0=nowWall()/86400L; for(int d=0;d<4;d++){ calSel=t0+d; shot((String("i_cal_")+d).c_str(),drawCalendarA); } calSel=-1;
        page=5; for(int v=0;v<4;v++){ voiceBumpDay=localDayNumber(); voiceBump=v; shot((String("i_today_")+v).c_str(),drawHoroscopeA); } voiceBump=0; }
      page=0; navInside=false;
    }
    { time_t keep=sim_now; struct tm t3={}; t3.tm_year=126;t3.tm_mon=11;t3.tm_mday=10;t3.tm_hour=9; sim_now=mktime(&t3); nudgeDay=-1; long keepN=nCal; nCal=0; shot("e_cal_little",drawCalendarA); calSel=daysFromCivil(2026,12,11); shot("e_cal_little_day",drawCalendarA); calSel=-1; sim_now=keep; nudgeDay=-1; nCal=keepN; }
  }
#endif
#if BOARD_NATIVE
  { VBoat sb[]={{"ana-sj",48.50757f,-122.677383f,204.0f,-1,"",true},
{"ana-sj",48.597155f,-122.94352f,325.0f,-1,"",true},
{"ana-sj",48.547932f,-122.92993f,43.0f,-1,"",false},
{"ana-sj",48.536268f,-123.013335f,221.0f,-1,"",false},
{"pt-cou",48.153195f,-122.672448f,16.0f,-1,"",false},
{"muk-cl",47.974627f,-122.349217f,327.0f,-1,"",true},
{"muk-cl",47.950845f,-122.297167f,159.0f,-1,"",true},
{"ed-king",47.813445f,-122.385797f,107.0f,-1,"",true},
{"ed-king",47.794878f,-122.494267f,294.0f,-1,"",true},
{"sea-bi",47.619578f,-122.49619f,311.0f,-1,"",false},
{"sea-bi",47.58776f,-122.353402f,179.0f,-1,"",true},
{"sea-br",47.602f,-122.340115f,82.0f,-1,"",true},
{"sea-br",47.56516f,-122.59884f,219.0f,-1,"",false},
{"f-v-s",47.523195f,-122.39689f,94.0f,-1,"",true},
{"f-v-s",47.515097f,-122.483015f,71.0f,-1,"",false},
{"f-v-s",47.510712f,-122.463135f,231.0f,-1,"",true},
{"pd-tal",47.306442f,-122.514165f,172.0f,-1,"",true}};
    nAllB=0; for(auto&b:sb){ allB[nAllB++]=b; }
    { const char* nm[]={"Yakima","Samish","Chelan","Kaleetan","Salish","Tokitae","Suquamish","Puyallup","Spokane","Tacoma","Wenatchee","Chimacum","Kitsap","Issaquah","Cathlamet","Kittitas","Chetzemoka","Sealth","Walla Walla","Tillikum","Kennewick"}; for(int i=0;i<nAllB;i++) allB[i].name=nm[i%21]; }
    for(int i=0;i<nAllB;i++) if(!allB[i].atDock){ allB[i].late = (allB[i].route=="ed-king")?6:(allB[i].route=="f-v-s")?4:1; allB[i].eta="6:21"; }
    auto td=[&](int id,const char* t0,const char* t1,const char* t2,const char* ds){ const char* t[3]={t0,t1,t2}; ntdep[id]=3; tdepMs[id]=1; for(int i=0;i<3;i++){ tdep[id][i].time=t[i]; tdep[id][i].dests=ds; tdep[id][i].cars=40+i*30; tdep[id][i].cxl=false; } };
    td(8,"2026-11-30T17:55:00","2026-11-30T18:40:00","2026-11-30T19:30:00","K"); td(12,"2026-11-30T18:20:00","2026-11-30T19:05:00","2026-11-30T19:55:00","E");
    td(9,"2026-11-30T17:45:00","2026-11-30T18:30:00","2026-11-30T19:15:00","VS"); td(22,"2026-11-30T17:58:00","2026-11-30T18:50:00","2026-11-30T19:35:00","F"); td(20,"2026-11-30T18:10:00","2026-11-30T18:55:00","2026-11-30T19:40:00","FV");
    td(1,"2026-11-30T18:25:00","2026-11-30T20:05:00","2026-11-30T21:30:00","LSOF"); td(10,"2026-11-30T18:15:00","2026-11-30T19:50:00","2026-11-30T22:10:00","OA"); td(15,"2026-11-30T18:40:00","2026-11-30T20:30:00","2026-11-30T21:45:00","SLA");
    page=0; int fv[]={-1,0,1,3,6,4}; const char* fn[]={"w_overview","w_anasj","w_ptcou","w_edking","w_fvs","w_seabi"};
    for(int i=0;i<6;i++){ fView=fv[i]; nativeDraw(0); display.savePPM((String(OUT_PREFIX "")+fn[i]+".ppm").c_str()); }
    fView=4; }
  { int np[]={0,1,2,3,4,5,6,10}; const char* nn[]={"n_ferry","n_sailings","n_weather","n_rain","n_cal","n_today","n_tides","n_quote"};
    cfgIcal="https://example.com/cal.ics";
    for(int i=0;i<8;i++){ page=np[i]; nativeDraw(np[i]); display.savePPM((String(OUT_PREFIX "")+nn[i]+".ppm").c_str()); }
    { Boat keep0=boats[0], keep2=boats[2]; boats[0]={"Wenatchee",47.6229f,-122.5080f,250,false}; boats[2]={"Tacoma",47.6225f,-122.5070f,250,false}; boats[0].late=-1; boats[2].late=-1; page=0; fView=4; boatCard=-1; nativeDraw(0); display.savePPM(OUT_PREFIX "n_ferry_dock.ppm"); boats[0]=keep0; boats[2]=keep2; }
    page=0; fView=4; boatCard=0; nativeDraw(0); display.savePPM(OUT_PREFIX "n_card_tacoma.ppm"); boatCard=20; nativeDraw(0); display.savePPM(OUT_PREFIX "n_card_tillikum.ppm"); boatCard=-1;
    { time_t keep=sim_now; struct tm t3={}; t3.tm_year=126;t3.tm_mon=11;t3.tm_mday=10;t3.tm_hour=9; sim_now=mktime(&t3); nudgeDay=-1; nCal=0; calOk=true; page=4; nativeDraw(4); display.savePPM(OUT_PREFIX "n_cal_little.ppm"); calSel=daysFromCivil(2026,12,12); nativeDraw(4); display.savePPM(OUT_PREFIX "n_cal_pick.ppm"); calSel=-1; sim_now=keep; nudgeDay=-1; }
    rainLayer=2; page=3; nativeDraw(3); display.savePPM(OUT_PREFIX "n_wind.ppm"); rainLayer=1; rainZoom=1; nativeDraw(3); display.savePPM(OUT_PREFIX "n_temp_wide.ppm"); rainZoom=0; rainLayer=0;
    page=2; fcView=1; nativeDraw(2); display.savePPM(OUT_PREFIX "n_forecast3.ppm"); fcView=0;
    page=3; rainZoom=1; nativeDraw(3); display.savePPM(OUT_PREFIX "n_rain_wide.ppm"); rainZoom=0;
    for(int L=1;L<5;L++){ rainLayer=L; nativeDraw(3); display.savePPM((String(OUT_PREFIX "n_layer")+L+".ppm").c_str()); } rainLayer=0;
    managerOn=true; mgrCursor=2; render(drawPageManager,false,true); display.savePPM(OUT_PREFIX "n_mgr.ppm"); managerOn=false; page=0;
    setupSsid="NextBoat-Kitchen"; setupPass="tide-4821"; setupMsg=""; inSetup=true; noWifiIcon=true; render(drawSetupScreen,false,true); display.savePPM(OUT_PREFIX "n_setup.ppm");
    setupMsg="Couldn't join Gilmore House. Check the password, then save again on your phone."; render(drawSetupScreen,false,true); display.savePPM(OUT_PREFIX "n_setup_err.ppm");
    doneKeyOk=true; doneGeoOk=false; render(drawDoneScreen,false,true); display.savePPM(OUT_PREFIX "n_done.ppm");
    render(drawSplashA,false,true); display.savePPM(OUT_PREFIX "n_splash.ppm");
    inSetup=false; wifiUpUI=false; wifiLostAt=sim_now-900; page=2; nativeDraw(2); display.savePPM(OUT_PREFIX "n_wifi_off.ppm");
    wifiWarnOn=true; page=0; nativeDraw(0); display.savePPM(OUT_PREFIX "n_wifi_warn.ppm"); wifiWarnOn=false;
    updAvail=true; updLatest="1.12.0"; nativeDraw(0); display.savePPM(OUT_PREFIX "n_update.ppm"); updAvail=false; wifiUpUI=true; inSetup=true; render(drawWelcomeA,false,true); display.savePPM(OUT_PREFIX "n_welcome.ppm"); inSetup=false; cfgIcal=""; }
#endif
  cfgDark=0; shot("1b_ferry_light",drawFerryB); cfgDark=1;
  setupSsid="NextBoat-Kitchen"; setupPass="tide-4821"; setupMsg=""; noWifiIcon=true; shot("9_setup",drawSetupScreen);
  setupMsg="Couldn't join Gilmore House. Check the password, then save again on your phone."; shot("9b_setup_err",drawSetupScreen);
  doneKeyOk=true; doneGeoOk=true; shot("9c_done",drawDoneScreen); noWifiIcon=false;
  scanWifi(); inSetup=true; FILE*f=fopen(OUT_PREFIX "setup_page.html","w"); fputs(settingsForm(true).c_str(),f); fclose(f);
  inSetup=false; f=fopen(OUT_PREFIX "settings_page.html","w"); fputs(settingsForm(false).c_str(),f); fclose(f);
  // save handler test
  inSetup=true; server.args={{"name","Living Room"},{"ssid",""},{"ssid2","Shop"},{"pass","pw123456"},{"place","98110"},{"wsdot",""},{"pg0","on"},{"pg2","on"},{"route","1"},{"dark","0"}};
  handleSave(); printf("after save: name=%s ssid=%s pass=%s place=%s wsdot=%s mask=%x route=%d dark=%d pending=%d slug=%s\n",cfgName.c_str(),cfgSsid.c_str(),cfgPass.c_str(),cfgPlace.c_str(),cfgWsdot.c_str(),pgMask,routeSel,cfgDark,pendingJoin,slugName(cfgName,true).c_str());
  printf("wifiQR: %s\n",wifiQR("My;Net","p:a,ss").c_str());
  // ---- quote page ----
  { std::set<int> seen; long d0=(daysFromCivil(2026,12,3)/QUOTE_N)*QUOTE_N; for(long d=d0; d<d0+QUOTE_N; d++) seen.insert(quoteIndexForDay(d));
    printf("quote cycle: %d distinct of %d\n",(int)seen.size(),QUOTE_N); }
  int want[]={229,24,335,350,340,157,345}; const char* nm[]={"q1_short","q2_medium","q3_long","q4_longest","q5_umlaut","q6_reveal","q7_train"};
  for(int w=0;w<7;w++){ long d0=daysFromCivil(2026,12,3), d=d0; while(quoteIndexForDay(d)!=want[w]) d++;
    sim_now = (time_t)((d)*86400L + 20*3600L);  // 12:00 Pacific
    quoteRevealDay = d; quoteReveal = (w==5); shot(nm[w],drawQuote); }
  // ---- settings migration: old firmware saved 10 pages ----
  { Preferences p; p.begin("disp",false); uint8_t o[10]={2,0,1,3,4,5,6,7,8,9}; p.putBytes("order",o,10); p.putUInt("mask",0x7F); p.end();
    Preferences q; q.begin("disp",false); q.st().erase("dispnpg"); q.end();
    loadSettings(); printf("migrated order:"); for(int i=0;i<NPG;i++) printf(" %d",pgOrder[i]); printf("  mask=%x\n",pgMask); }
  // ---- button timing: long press acts while still held ----
  { for(int i=0;i<64;i++) sim_keys[i]=1;
    sim_keys[KEY_HOME]=0; unsigned long t0=sim_millis; int e1=pollEvent(); unsigned long dt=sim_millis-t0;
    int e2=pollEvent(); sim_keys[KEY_HOME]=1; int e3=pollEvent();
    sim_keys[KEY_HOME]=0; int dummy=0; (void)dummy;
    // short tap: press then release before LONG_MS -> simulate by releasing inside delay is not possible; just check states
    sim_keys[KEY_HOME]=1;
    sim_keys[KEY_HOME]=0; sim_keys[KEY_OK]=0; t0=sim_millis; int e4=pollEvent(); unsigned long dt2=sim_millis-t0; int e5=pollEvent(); sim_keys[KEY_HOME]=1; sim_keys[KEY_OK]=1; int e6=pollEvent();
    printf("menu hold -> %d after %lu ms (want %d), still held -> %d, released -> %d | combo -> %d after %lu ms (want %d), still held -> %d, released -> %d\n",
      e1,dt,EV_MENULONG,e2,e3,e4,dt2,EV_SETUP,e5,e6); }
  // ---- horoscope: local (no key) in each voice, other signs, and the API layout ----
  { String keep = cfgAstro; cfgAstro = ""; { struct tm t2={}; t2.tm_year=126;t2.tm_mon=11;t2.tm_mday=3;t2.tm_hour=18; t2.tm_isdst=0; sim_now=mktime(&t2); }
    for (int v = 0; v < 4; v++) { cfgVoice = v + 1; char nm[24]; snprintf(nm, 24, "h_voice%d", v); shot(nm, drawHoroscopeA); }
    cfgVoice = 0;
    const char* bd[4] = {"1985-12-10", "1990-05-05", "1992-06-01", "1988-04-02"}; const char* nm2[4] = {"h_sag", "h_tau", "h_gem", "h_ari"};
    for (int i = 0; i < 4; i++) { cfgBday = bd[i]; printf("%s -> sign %d\n", bd[i], ownerSign()); shot(nm2[i], drawHoroscopeA); }
    cfgBday = "1985-06-21"; cfgBtime = "01:00"; printf("cusp 1985-06-21 01:00 -> %d\n", ownerSign()); cfgBtime = "23:00"; printf("cusp 1985-06-21 23:00 -> %d\n", ownerSign());
    cfgBday = ""; cfgBtime = ""; cfgAstro = "x"; hsOk = true; shot("h_api", drawHoroscopeA); cfgAstro = keep; }
  // ---- refresh logic: ferry bands, no full refresh on buttons, idle clean-up ----
  { printf("--- refresh test\n"); page = 0; managerOn = false; firstDraw = true; lastKeyMs = sim_millis;
    drawNow(false);                                   // first draw: full
    sim_now += 60; refreshIfChanged();                // clock + countdown: header and bar bands only
    boats[0].lat += 0.003f; refreshIfChanged();       // a boat moves: map band only
    page = 1; drawNow(false); page = 0; drawNow(false);   // page changes: partial, never full
    for (int i = 0; i < 6; i++) { page = (i % 2) ? 0 : 2; drawNow(false); }
    printf("partialCount %d, due but keys recent -> ", partialCount); maintainPanel(); printf("(no full above = ok)\n");
    sim_millis += 130000; maintainPanel(); printf("after 130 s idle partialCount %d (0 = cleaned)\n", partialCount); }
  // ---- quote swaps + rocker queue ----
  { quoteSwapDay = -1; shot("q_normal", drawQuote);
    printf("motivate ok=%d", quoteSwap(1)); printf(" again=%d mood=%d\n", quoteSwap(0), QUOTE_MOOD[quoteSwapIdx]); shot("q_motivated", drawQuote);
    quoteSwapDay = -1; printf("demotivate ok=%d mood=%d\n", quoteSwap(0), QUOTE_MOOD[quoteSwapIdx]); shot("q_demotivated", drawQuote);
    navQueue = 3; int e1 = pollEvent(), e2 = pollEvent(), e3 = pollEvent(), e4 = pollEvent(); printf("rocker queue -> %d %d %d %d (want %d x3 then %d)\n", e1, e2, e3, e4, EV_NEXT, EV_NONE); }
  printf("done\n");
}

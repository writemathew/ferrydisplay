// Host-side stand-in for the Arduino core: just enough to compile and render the sketch on a PC.
#define SIM_HOST 1
#define bit(b) (1UL << (b))
#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <algorithm>
#include <functional>
#define PROGMEM
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_pointer(a) (*(void* const*)(a))
#ifndef PI
#define PI 3.14159265358979f
#endif
#define DEG_TO_RAD 0.017453292519943295
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
typedef uint8_t byte;
class String {
 public:
  std::string s;
  String() {}
  String(const char* c): s(c?c:"") {}
  String(const std::string& c): s(c) {}
  String(char c): s(1,c) {}
  String(int v): s(std::to_string(v)) {}
  String(unsigned v): s(std::to_string(v)) {}
  String(long v): s(std::to_string(v)) {}
  String(unsigned long v): s(std::to_string(v)) {}
  String(float v,int d=2){char b[40];snprintf(b,sizeof b,"%.*f",d,v);s=b;}
  String(double v,int d=2){char b[40];snprintf(b,sizeof b,"%.*f",d,v);s=b;}
  unsigned length() const {return s.size();}
  char charAt(int i) const {return (i>=0&&i<(int)s.size())?s[i]:0;}
  void setCharAt(int i,char c){ if(i>=0&&i<(int)s.size()) s[i]=c; }
  char operator[](int i) const {return charAt(i);}
  String substring(int a,int b=-1) const {if(b<0||b>(int)s.size())b=s.size(); if(a>b)return "";return s.substr(a,b-a);}
  int indexOf(const String& t,int from=0) const {auto p=s.find(t.s,from);return p==std::string::npos?-1:(int)p;}
  int indexOf(char c,int from=0) const {auto p=s.find(c,from);return p==std::string::npos?-1:(int)p;}
  int lastIndexOf(char c) const {auto p=s.rfind(c);return p==std::string::npos?-1:(int)p;}
  bool startsWith(const String& t) const {return s.compare(0,t.s.size(),t.s)==0;}
  bool endsWith(const String& t) const {return s.size()>=t.s.size()&&s.compare(s.size()-t.s.size(),t.s.size(),t.s)==0;}
  void replace(const String& a,const String& b){if(a.s.empty())return;size_t p=0;while((p=s.find(a.s,p))!=std::string::npos){s.replace(p,a.s.size(),b.s);p+=b.s.size();}}
  void trim(){size_t a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos){s="";return;}size_t b=s.find_last_not_of(" \t\r\n");s=s.substr(a,b-a+1);}
  void toUpperCase(){for(auto&c:s)c=toupper(c);}
  void toLowerCase(){for(auto&c:s)c=tolower(c);}
  long toInt() const {return atol(s.c_str());}
  float toFloat() const {return (float)atof(s.c_str());}
  bool isEmpty() const {return s.empty();}
  const char* c_str() const {return s.c_str();}
  bool concat(const String& t){s+=t.s;return true;}
  String& operator+=(const String& t){s+=t.s;return *this;}
  String& operator+=(char c){s+=c;return *this;}
  bool operator==(const String& t) const {return s==t.s;}
  bool operator==(const char* t) const {return s==t;}
  bool operator!=(const String& t) const {return s!=t.s;}
  bool operator!=(const char* t) const {return s!=t;}
  bool operator<(const String& t) const {return s<t.s;}
  bool operator>(const String& t) const {return s>t.s;}
  bool operator<=(const String& t) const {return s<=t.s;}
  bool operator>=(const String& t) const {return s>=t.s;}
  void reserve(unsigned n){s.reserve(n);}
  void remove(unsigned i,unsigned n=1000000){s.erase(i,n);}
};
inline String operator+(const String& a,const String& b){return String(a.s+b.s);}
inline String operator+(const String& a,const char* b){return String(a.s+b);}
inline String operator+(const char* a,const String& b){return String(std::string(a)+b.s);}
inline String operator+(const String& a,char b){return String(a.s+b);}
inline String operator+(const String& a,int b){return String(a.s+std::to_string(b));}
extern unsigned long sim_millis;
inline unsigned long millis(){return sim_millis;}
inline void delay(unsigned long ms){sim_millis+=ms;}
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
extern int sim_keys[64];
inline int digitalRead(int p){return sim_keys[p&63];}
struct SerialT{ void flush(){} void begin(int){} void println(const String& s){puts(s.c_str());} void println(const char* s){puts(s);} void print(const String& s){fputs(s.c_str(),stdout);} 
  template<typename... A> void printf(const char* f,A... a){::printf(f,a...);} };
extern SerialT Serial;
extern time_t sim_now;
inline time_t sim_time(time_t* t){if(t)*t=sim_now;return sim_now;}
#define time(x) sim_time(x)
inline bool getLocalTime(struct tm* t,int=0){time_t n=sim_now;localtime_r(&n,t);return true;}
inline void configTzTime(const char*,const char*,const char*){}
struct ESPT{ unsigned freeHeap(){return 200000;} void restart(){} };
extern ESPT ESP;
#ifndef NAN
#define NAN (0.0f/0.0f)
#endif

using std::isnan; using std::isinf;
template<class A,class B> typename std::common_type<A,B>::type min(A a,B b){return a<b?a:b;}
template<class A,class B> typename std::common_type<A,B>::type max(A a,B b){return a>b?a:b;}

inline uint32_t esp_random(){return 0x12345678u*7+rand();}
#ifndef FPSTR
#define FPSTR(x) String(x)
#endif
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif
#define CHANGE 3
inline int digitalPinToInterrupt(int p){return p;}
inline void attachInterrupt(int, void(*)(), int){}
inline void noInterrupts(){} inline void interrupts(){}
#define GPIO_IN_REG 0
extern int sim_keys[64];
inline unsigned REG_READ(int){unsigned v=0; for(int i=0;i<16;i++) if(sim_keys[i]) v|=1u<<i; return v;}
#define ADC_11db 3
inline void analogSetPinAttenuation(int,int){}
inline int analogReadMilliVolts(int){ return 1300; }
inline void delayMicroseconds(int){}

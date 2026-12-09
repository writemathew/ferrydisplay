#pragma once
#include "Arduino.h"
#include <map>
struct Preferences{ static std::map<std::string,std::string>& st(){static std::map<std::string,std::string> m;return m;}
 std::string ns;
 String getString(const char* k,const String& d){auto it=st().find(ns+k);return it==st().end()?d:String(it->second.c_str());} void putString(const char* k,const String& v){st()[ns+k]=v.c_str();}
 float getFloat(const char* k,float d){auto it=st().find(ns+k);return it==st().end()?d:(float)atof(it->second.c_str());} void putFloat(const char* k,float v){st()[ns+k]=std::to_string(v);}
 int32_t getInt(const char* k,int32_t d){auto it=st().find(ns+k);return it==st().end()?d:(int32_t)atol(it->second.c_str());} void putInt(const char* k,int32_t v){st()[ns+k]=std::to_string(v);}
 uint8_t getUChar(const char* k,uint8_t d){return (uint8_t)getUInt(k,d);} void putUChar(const char* k,uint8_t v){putUInt(k,v);}
 size_t getBytesLength(const char* k){auto it=st().find(ns+k);return it==st().end()?0:it->second.size();} void clear(){} bool isKey(const char* k){return st().count(ns+k);} bool begin(const char* n,bool=false){ns=n;return true;} void end(){}
 uint32_t getUInt(const char* k,uint32_t d){auto it=st().find(ns+k);return it==st().end()?d:(uint32_t)atol(it->second.c_str());} void putUInt(const char* k,uint32_t v){st()[ns+k]=std::to_string(v);}
 size_t getBytes(const char* k,void* b,size_t n){auto it=st().find(ns+k);if(it==st().end())return 0;size_t m=std::min(n,it->second.size());memcpy(b,it->second.data(),m);return m;} void putBytes(const char* k,const void* b,size_t n){st()[ns+k]=std::string((const char*)b,n);} };

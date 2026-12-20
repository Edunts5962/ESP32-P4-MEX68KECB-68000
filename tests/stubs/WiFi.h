#pragma once
#include "Arduino.h"
#include <cstdio>
struct IPAddress { uint8_t bytes[4]; IPAddress(uint8_t a=0,uint8_t b=0,uint8_t c=0,uint8_t d=0):bytes{a,b,c,d}{} uint8_t operator[](int i)const{return bytes[i];} operator uint32_t()const{return uint32_t(bytes[0])|(uint32_t(bytes[1])<<8)|(uint32_t(bytes[2])<<16)|(uint32_t(bytes[3])<<24);} String toString()const{char x[20];snprintf(x,sizeof(x),"%u.%u.%u.%u",bytes[0],bytes[1],bytes[2],bytes[3]);return x;} };
constexpr int WIFI_STA=1,WL_CONNECTED=3,WIFI_SCAN_FAILED=-2,WIFI_SCAN_RUNNING=-1;
enum arduino_event_id_t { ARDUINO_EVENT_WIFI_STA_CONNECTED, ARDUINO_EVENT_WIFI_STA_GOT_IP, ARDUINO_EVENT_WIFI_STA_DISCONNECTED };
struct arduino_event_info_t { struct { int reason; } wifi_sta_disconnected; };
constexpr int WIFI_ALL_CHANNEL_SCAN=1,WIFI_CONNECT_AP_BY_SIGNAL=1;
struct WiFiStub { void (*callback)(arduino_event_id_t,arduino_event_info_t)=nullptr;
 void onEvent(void (*cb)(arduino_event_id_t,arduino_event_info_t)){callback=cb;}
 void setScanMethod(int){} void setSortMethod(int){} int encryptionType(int){return 3;}
 int modeCalls=0,beginCalls=0,scanCalls=0,disconnectCalls=0,link=0,scanResult=-1; bool modeOK=true; void persistent(bool){} bool mode(int){++modeCalls;return modeOK;} void setAutoReconnect(bool){} void setHostname(const char*){} String lastSSID,lastKey;int begin(const char* ssid,const char* key){lastSSID=ssid;lastKey=key;++beginCalls;return 0;} void disconnect(bool,bool){++disconnectCalls;link=0;} int status(){return link;} IPAddress localIP(){return IPAddress(192,168,1,145);} IPAddress subnetMask(){return IPAddress(255,255,255,0);} int RSSI(){return -45;} int RSSI(int i){return -40-i*10;} int channel(int){return 6;} String SSID(int i){return i==1?"host-test":"TestNet";} void scanDelete(){} int scanNetworks(bool){++scanCalls;return -1;} int scanComplete(){return scanResult;} };
extern WiFiStub WiFi;

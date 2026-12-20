#pragma once
#include "WiFi.h"
#include <functional>
#include <map>
enum HTTPMethod{HTTP_GET,HTTP_POST};
struct ClientStub{IPAddress peer{192,168,1,10};IPAddress remoteIP(){return peer;}void stop(){}};
struct WebServer { static WebServer* instance; std::map<std::pair<String,int>,std::function<void()>> handlers; std::function<void()> missing; std::map<String,String> args,headers; ClientStub peer; String host="192.168.1.145",response;int code=0;bool running=false;explicit WebServer(int){instance=this;}void begin(){running=true;}void stop(){running=false;}std::function<void()> handleHook;void handleClient(){if(handleHook){auto hook=handleHook;handleHook=nullptr;hook();}}ClientStub& client(){return peer;}String hostHeader(){return host;}void send(int c,const char*,const String& s){code=c;response=s;}void send_P(int c,const char*,const char* s){send(c,"",s);}void sendHeader(const char*,const char*){}void setContentLength(size_t){}void sendContent(const char* p,size_t n){response.append(p,n);}void collectHeaders(const char*[],size_t){}void on(const char* p,HTTPMethod m,std::function<void()> fn){handlers[{p,m}]=fn;}void onNotFound(std::function<void()> fn){missing=fn;}String header(const char* s){return headers[s];}String arg(const char*s){return args[s];}void call(const char*p,HTTPMethod m){auto it=handlers.find({p,m});if(it!=handlers.end())it->second();else missing();}};

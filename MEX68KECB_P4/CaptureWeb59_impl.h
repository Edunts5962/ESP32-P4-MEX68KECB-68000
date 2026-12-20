#include "CaptureWeb59.h"
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
static bool captureWebReady59(){
    return SafeSD::mounted&&!captureBusy59();
}
static bool captureWebPath59(char* path,size_t cap,uint64_t& size){
    String session=web.arg("session"),name=web.arg("name"),bytes=web.arg("size");
    if(strlen(session.c_str())!=session.length()||strlen(name.c_str())!=name.length()||!Capture59::session(session.c_str())||!Capture59::leaf(name.c_str())||!bytes.length()||bytes.length()>7)return false;
    size=0;
    for(unsigned i=0;i<bytes.length();++i){
        char c=bytes[i];
        if(c<'0'||c>'9')return false;
        size=size*10+unsigned(c-'0');
    }
    int n=snprintf(path,cap,"%s/%s/%s",Capture59::Root,session.c_str(),name.c_str());
    return n>0&&size_t(n)<cap&&Capture59::path(path)&&size>=4&&size<=Capture59::MaxJpeg;
}
static void captureWebList59(){
    if(!SafeSD::mounted){
        web.send(409,"text/plain","SD unavailable; recover RAM JPEG before reboot");
        return;
    }
    if(!captureWebReady59()){
        web.send(409,"text/plain","SD / transfer busy");
        return;
    }
    String session=web.arg("session"),offsetArg=web.arg("offset");
    unsigned offset=0;
    if(offsetArg.length()>5||strlen(session.c_str())!=session.length()||(session.length()&&!Capture59::session(session.c_str()))){
        web.send(400,"text/plain","Invalid session or offset");
        return;
    }
    for(unsigned i=0;i<offsetArg.length();++i){
        char c=offsetArg[i];
        if(c<'0'||c>'9'){
            web.send(400,"text/plain","Invalid offset");
            return;
        }
        offset=offset*10+unsigned(c-'0');
    }
    if(offset>10000){
        web.send(400,"text/plain","Offset limit");
        return;
    }
    char path[80];
    snprintf(path,sizeof path,"%s%s%s",Capture59::Root,session.length()?"/":"",session.c_str());
    // Small batch on heap to avoid consuming the UI task stack.
    auto* batch=static_cast<SafeSD::Entry*>(malloc(32*sizeof(SafeSD::Entry)));
    if(!batch){
        web.send(503,"text/plain","Memory unavailable");
        return;
    }
    bool complete=false;
    unsigned n=0;
    if(!SafeSD::captureList59(path,batch,32,offset,n,complete)){
        free(batch);
        web.send(409,"text/plain",SafeSD::captureError59());
        return;
    }
    String out="{\"items\":[";
    bool first=true;
    for(unsigned i=0;i<n;++i){
        auto& e=batch[i];
        if(session.length()?e.directory||!Capture59::leaf(e.name):!e.directory||!Capture59::session(e.name))continue;
        char item[128];
        snprintf(item,sizeof item,"%s{\"name\":\"%s\",\"size\":%lu}",first?"":",",e.name,(unsigned long)e.bytes);
        out+=item;
        first=false;
    }
    free(batch);
    char tail[70];
    snprintf(tail,sizeof tail,"],\"done\":%s,\"next\":%u}",(complete||!n)?"true":"false",offset+n);
    out+=tail;
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",out);
}
static void captureWebImage59(){
    char path[100];
    uint64_t size=0,actual=0;
    if(!captureWebReady59()||!captureWebPath59(path,sizeof path,size)||!SafeSD::captureInfo59(path,actual)||size!=actual){
        web.send(409,"text/plain","Missing or stale image / SD busy");
        return;
    }
    FIL file={
    };
    if(!SafeSD::openRead(file,path)){
        web.send(404,"text/plain","Open failed");
        return;
    }
    auto* block=static_cast<uint8_t*>(malloc(4096));
    if(!block){
        f_close(&file);
        web.send(503,"text/plain","Memory unavailable");
        return;
    }
    web.sendHeader("Cache-Control","no-store");
    web.setContentLength(size);
    web.send(200,"image/jpeg","");
    CpuTask139::Window parallel(cpu139);
    size_t left=size;
    while(left){
        UINT n=0;
        UINT want=UINT(std::min<size_t>(left,4096));
        if(f_read(&file,block,want,&n)!=FR_OK||n!=want)break;
        web.sendContent(reinterpret_cast<const char*>(block),n);
        left-=n;
    }
    f_close(&file);
    free(block);
    if(left)web.client().stop();
}
static void captureWebDelete59(){
    char path[100];
    uint64_t size=0;
    if(strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        web.send(403,"text/plain","Explicit confirmation required");
        return;
    }
    if(SafeSD::captureWriteLocked59()){
        web.send(409,"text/plain","SD read-only after write error; recover captures before reboot");
        return;
    }
    if(!captureWebReady59()||!captureWebPath59(path,sizeof path,size)||!SafeSD::captureDelete59(path,size)){
        web.send(409,"text/plain","Delete refused / stale selection / SD busy");
        return;
    }
    web.send(200,"text/plain","OK");
}
#endif
static void captureWebRoutes59(){
    web.on("/captures",HTTP_GET,[]{web.send_P(200,"text/html; charset=utf-8",CAPTURE_WEB59);});
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
    web.on("/captures/list",HTTP_GET,captureWebList59);
    web.on("/captures/image",HTTP_GET,captureWebImage59);
    web.on("/captures/delete",HTTP_POST,captureWebDelete59);
    web.on("/captures/status",HTTP_GET,[]{
        char s[180];snprintf(s,sizeof s,"{\"mounted\":%s,\"writeLocked\":%s,\"pendingBytes\":%u,\"pendingScreen\":\"%s\"}",SafeSD::mounted?"true":"false",SafeSD::captureWriteLocked59()?"true":"false",unsigned(capturePendingSize59),capturePendingName59);
        web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",s);
    });
    web.on("/captures/pending",HTTP_GET,[]{
        if(!capturePending59||!Capture59::jpeg(capturePending59,capturePendingSize59)){web.send(404,"text/plain","No RAM capture");return;}
        web.sendHeader("Cache-Control","no-store");
        web.sendHeader("Content-Disposition","attachment; filename=CAPTURE_RAM.jpg");
        web.setContentLength(capturePendingSize59);web.send(200,"image/jpeg","");
        for(size_t offset=0;offset<capturePendingSize59;){
            const size_t count=std::min<size_t>(4096,capturePendingSize59-offset);
            web.sendContent(reinterpret_cast<const char*>(capturePending59+offset),count);offset+=count;
        }
        // Keep the JPEG until the user explicitly confirms discard; a download
        // may have failed at the browser even after a successful HTTP response.
    });
    web.on("/captures/pending/discard",HTTP_POST,[]{
        if(strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){web.send(403,"text/plain","Explicit confirmation required");return;}
        captureDiscardPending59();dirty=true;web.send(200,"text/plain","OK");
    });
    web.on("/captures/space",HTTP_GET,[]{uint64_t bytes=0;if(!captureWebReady59()||SafeSD::captureWriteLocked59()||!SafeSD::space24(bytes)){web.send(409,"text/plain","SD unavailable");return;}char s[80];snprintf(s,sizeof s,"{\"free\":%llu}",(unsigned long long)bytes);web.send(200,"application/json",s);});
#else
    web.on("/captures/list",HTTP_GET,[]{web.send(503,"text/plain","SD capture requires hardware");});
#endif
}

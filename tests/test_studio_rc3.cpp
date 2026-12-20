// Test the actual TFT renderer and hit handlers on a host framebuffer.
#include "../MEX68KECB_P4/P4_App.cpp"
#include <cassert>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>
#include <sstream>
#include <openssl/sha.h>
#include "../MEX68KECB_P4/src/musashi/m68k.h"
static uint32_t clockMs=1000; static uint16_t frame[800*480]; static const char* romFile=nullptr;
SerialStub Serial; ESPStub ESP; WiFiStub WiFi; WebServer* WebServer::instance=nullptr;
void SerialStub::begin(unsigned){} void SerialStub::println(const char*){} int SerialStub::available(){return 0;}int SerialStub::read(){return -1;}size_t SerialStub::write(uint8_t){return 1;}
uint32_t millis(){return clockMs;}uint32_t micros(){return clockMs*1000;}void delay(unsigned long n){clockMs+=n;}
int esp_reset_reason(){return 0;}int mbedtls_sha256(const unsigned char* b,size_t n,unsigned char* out,int){SHA256(b,n,out);return 0;}
bool Preferences::begin(const char*,bool){return false;}void Preferences::end(){}bool Preferences::getBool(const char*,bool b){return b;}size_t Preferences::putBool(const char*,bool){return 0;}size_t Preferences::getBytesLength(const char*){return 0;}size_t Preferences::getBytes(const char*,void*,size_t){return 0;}size_t Preferences::putBytes(const char*,const void*,size_t){return 0;}
namespace Display{const char* faultReason(){return "NONE";}uint32_t ppaFailures(){return 0;}uint32_t backlightFailures(){return 0;}uint32_t dmaCompletions(){return 0;}bool mockScanPending59=false;bool service(){return !mockScanPending59;}uint32_t partialFrames(){return 0;}uint32_t lastRotatedPixels(){return 0;}uint32_t deferredPolls(){return 0;}bool qualifyPpa(uint32_t& sw,uint32_t& hw){sw=hw=0;return false;}bool ppaAvailable(){return false;}bool doubleBuffered(){return false;}uint32_t acceleratedFrames(){return 0;}uint32_t softwareFrames(){return 0;}uint32_t synchronizationFailures(){return 0;}uint32_t scanEvents(){return 0;}const char* scanEventSource(){return "HOST";}bool ready(){return true;}bool begin(){return true;}uint16_t* canvas(){return frame;}bool setBrightness(int){return true;}bool lastDedup=false; bool present(bool,uint32_t&,uint32_t&,bool dedup){lastDedup=dedup;return true;}}
namespace Touch{static Sample next26{};bool begin(){return true;}bool ready(){return true;}Sample poll(){return next26;}uint32_t errors(){return 0;}}
namespace SafeSD{
bool space24(uint64_t& value){value=1048576;return mounted;}
bool readProbe24(uint8_t*,size_t,unsigned& bytes){bytes=65536;return mounted;}
static std::map<std::string,size_t> extra143;
static std::map<std::string,bool> folders26;
bool mkdir26(const char* parent,const char* name){char dest[480];if(!FileOps143::folderDestination(parent,name,dest,sizeof dest)||folders26.count(dest))return false;folders26[dest]=true;return true;}
static size_t size143(const char* p){if(!strcmp(p,"/MEX68K/tapes/K7-09.wav"))return 154372;auto it=extra143.find(p);return it==extra143.end()?0:it->second;}
bool readChunk143(const char* p,uint64_t expected,size_t offset,uint8_t* data,size_t cap,size_t& got){got=0;if(!size143(p)||size143(p)!=expected||offset>expected)return false;got=std::min(cap,size_t(expected-offset));for(size_t i=0;i<got;++i)data[i]=uint8_t((offset+i)*17);return true;}
bool copy143(const char* p,const char* name,uint64_t expected,uint8_t*){char dest[480];if(size143(p)!=expected||!FileOps143::destination(p,name,dest,sizeof dest)||size143(dest))return false;extra143[dest]=expected;return true;}
// UI/HTTP fixture only: one known recoverable artifact. Real byte comparison is
// exercised independently by test_sd_readonly.cpp.
bool recoverCopy28(const char* p,const char* name,uint64_t expected,uint8_t*){
    if(strcmp(name,"RECOVER28.wav")||strcmp(p,"/MEX68K/tapes/K7-09.wav"))return false;
    return copy143(p,name,expected,nullptr);
}
bool rename143(const char* p,const char* name,uint64_t expected){char dest[480];if(!extra143.count(p)||size143(p)!=expected||!FileOps143::destination(p,name,dest,sizeof dest)||size143(dest))return false;extra143[dest]=expected;extra143.erase(p);return true;}
bool delete143(const char* p,const char* name,uint64_t expected){if(!extra143.count(p)||size143(p)!=expected||!FileOps143::confirmedName(p,name))return false;extra143.erase(p);return true;}
unsigned exports91=0;static std::string savedPath1322,savedData1322;static bool corruptRead1322=false;
static bool tapeFixture45=false, tapeReadError45=false;
static std::map<std::string,std::string> tapeFiles45,tapeFiles46;
static bool failTapeCommit50=false;
static bool isTape46(const char* p){return Cassette46::pathAllowed(p)||Cassette46::labelAllowed(p)||Cassette46::protectionAllowed(p);}
static const char* tapeRoot45="/MEX68K/tapes/basic";
static bool isTape45(const char* path){return !strncmp(path,"/MEX68K/tapes/basic/",20);}

bool recoverSource28(const char* path,const char* data,size_t n);
bool saveNewSource(const char* path,const char* data,size_t n){if(isTape46(path)){if(failTapeCommit50||tapeFiles46.count(path))return false;tapeFiles46[path]=std::string(data,n);return true;}if(tapeFixture45&&isTape45(path)){if(tapeFiles45.count(path+20))return false;tapeFiles45[path+20]=std::string(data,n);return true;}if(!strcasecmp(path,savedPath1322.c_str())||!strcasecmp(path,"/MEX68K/asm/Test.asm"))return false;++exports91;savedPath1322=path;savedData1322.assign(data,n);return true;}bool mounted=true;uint64_t capacity=0;uint32_t rejected=0;char message[96]="SD READ ONLY HOST";bool lockForNetwork(){return true;}void networkStarted(){}bool mount(){mounted=true;return true;}void unmount(){mounted=false;}bool readExact(const char* path,uint8_t* b,size_t n){if(!strcmp(path,"/MEX68K/s19/DEMO.BIN")&&n==4){const uint8_t bytes[]={0x70,0x07,0x60,0xfe};memcpy(b,bytes,n);return true;}if(!romFile||strcmp(path,"/MEX68K/rom/tutor13.bin"))return false;std::ifstream f(romFile,std::ios::binary);return bool(f.read((char*)b,n))&&f.peek()==EOF;}bool readText(const char* path,char* b,size_t cap,size_t& n){if(isTape46(path)){auto it=tapeFiles46.find(path);if(it==tapeFiles46.end()||it->second.size()>=cap)return false;n=it->second.size();memcpy(b,it->second.c_str(),n+1);return true;}if(tapeFixture45&&isTape45(path)){auto it=tapeFiles45.find(path+20);if(it==tapeFiles45.end()||it->second.size()>=cap)return false;n=it->second.size();memcpy(b,it->second.c_str(),n+1);return true;}if(savedPath1322==path){n=savedData1322.size();if(n>=cap)return false;memcpy(b,savedData1322.c_str(),n+1);if(corruptRead1322&&n)b[0]^=1;return true;}if(!strcmp(path,"/MEX68K/basic/Test.bas")||!strcmp(path,"/MEX68K/tapes/basic/DEMO.BAS")){const char* bsrc="10 PRINT 5\n20 PRINT 7\n";if(strlen(bsrc)>=cap)return false;n=strlen(bsrc);memcpy(b,bsrc,n+1);return true;}for(const auto& ex:studioExamples42){const std::string full=std::string("/MEX68K/examples/asm/")+ex.name;if(path==full){n=strlen(ex.source);if(n>=cap)return false;memcpy(b,ex.source,n+1);return true;}}const char* text="    ORG $1400\nL001:\n    MOVEQ #3,D0\nL002:\n    BRA.S *\n";if((strcmp(path,"/MEX68K/asm/Test.asm")&&strcmp(path,"/MEX68K/asm/Nested/Child.asm")&&strcmp(path,"/MEX68K/examples/asm/01_Compteur.asm"))||strlen(text)>=cap)return false;n=strlen(text);memcpy(b,text,n+1);return true;}unsigned list(const char* path,Entry* e,unsigned max,unsigned skip,bool dirs,bool* complete){if(!strcmp(path,"/MEX68K/tapes")&&max>100){unsigned i=0,n=0;for(auto& it:tapeFiles46){if(i++<skip)continue;if(n==max)break;snprintf(e[n].name,sizeof e[n].name,"%s",strrchr(it.first.c_str(),'/')+1);e[n].bytes=it.second.size();e[n].directory=false;++n;}if(complete)*complete=n<max;return n;}if(tapeFixture45&&!strcmp(path,tapeRoot45)){
    if(complete)*complete=false;
    if(tapeReadError45)return 0;
    unsigned n=0,i=0;
    // Reverse iteration to exercise sorting independent of directory order.
    for(auto it=tapeFiles45.rbegin();it!=tapeFiles45.rend();++it,++i){
        if(i<skip)continue;
        if(n==max)break;
        snprintf(e[n].name,sizeof e[n].name,"%s",it->first.c_str());e[n].bytes=it->second.size();e[n].directory=false;++n;
    }
    if(complete)*complete=n<max;
    return n;
}if(!strcmp(path,"/MEX68K/TREE16")){
    const unsigned total=15;unsigned n=0;
    for(unsigned j=skip;j<total&&n<max;++j,++n){snprintf(e[n].name,sizeof e[n].name,j<12?"Folder%02u":"File%02u.ASM",j);e[n].directory=j<12;e[n].bytes=e[n].directory?0:42;}
    if(complete)*complete=skip+n==total&&n<max;return n;
}if(complete)*complete=max>2||(!strcmp(path,tapeRoot45)&&skip>=1);if(!strcmp(path,"/SORTTEST")||!strcmp(path,"/SORTBIG")) {
    const unsigned total = !strcmp(path,"/SORTBIG") ? 513u : 14u;
    unsigned n=0;
    for (unsigned j=skip;j<total && n<max;++j,++n) {
        snprintf(e[n].name,sizeof e[n].name,"F%03u.ASM",total-j);
        e[n].bytes=j; e[n].directory=false;
    }
    if(complete)*complete=skip+n==total && n<max;
    return n;
 }if(!strcmp(path,"/MEX68K/asm")&&!folders26.empty()){
    // The test SD must expose directories created by mkdir26 to the folder picker.
    std::vector<std::pair<std::string,bool>> rows{{"Test.asm",false}};
    if(dirs){rows.emplace_back("Nested",true);const std::string prefix="/MEX68K/asm/";
        for(const auto& item:folders26){if(item.first.compare(0,prefix.size(),prefix))continue;const auto name=item.first.substr(prefix.size());if(name.find('/')==std::string::npos)rows.emplace_back(name,true);}}
    unsigned n=0;for(unsigned i=skip;i<rows.size()&&n<max;++i,++n){snprintf(e[n].name,sizeof e[n].name,"%s",rows[i].first.c_str());e[n].directory=rows[i].second;e[n].bytes=e[n].directory?0:48;}
    if(complete)*complete=skip+n>=rows.size();return n;
}if(!max||skip)return 0;if(!strcmp(path,"/MEX68K/tapes/basic")){strcpy(e[0].name,"DEMO.BAS");e[0].bytes=22;e[0].directory=false;return 1;}if(!strcmp(path,"/MEX68K/examples/asm")){strcpy(e[0].name,"01_Compteur.asm");e[0].bytes=48;e[0].directory=false;return 1;}if(!strcmp(path,"/")){strcpy(e[0].name,"MEX68K");e[0].directory=true; if(max>1){strcpy(e[1].name,"TREE16");e[1].directory=true;return 2;}return 1;}if(!strcmp(path,"/MEX68K")){strcpy(e[0].name,"asm");e[0].directory=true;if(max>1){strcpy(e[1].name,"basic");e[1].directory=true;return 2;}return 1;}if(!strcmp(path,"/MEX68K/tapes")){strcpy(e[0].name,"K7-09.wav");e[0].bytes=154372;e[0].directory=false;unsigned n=1;for(auto& it:extra143){if(n>=max)break;strcpy(e[n].name,strrchr(it.first.c_str(),'/')+1);e[n].bytes=it.second;e[n].directory=false;++n;}return n;}if(!strcmp(path,"/MEX68K/basic")){strcpy(e[0].name,"Test.bas");e[0].bytes=22;e[0].directory=false;return 1;}if(!strcmp(path,"/MEX68K/asm")){strcpy(e[0].name,"Test.asm");e[0].bytes=48;e[0].directory=false;if(dirs&&max>1){strcpy(e[1].name,"Nested");e[1].directory=true;e[1].bytes=0;return 2;}return 1;}if(!strcmp(path,"/MEX68K/asm/Nested")){strcpy(e[0].name,"Child.asm");e[0].directory=false;e[0].bytes=48;return 1;}return 0;}}
namespace SafeSD {
bool recoverSource28(const char* path,const char* data,size_t n){
    if(strcmp(path,"/MEX68K/asm/RECOVER28.ASM") && strcmp(path,"/MEX68K/basic/RECOVER28.BAS"))return false;
    return saveNewSource(path,data,n);
}
}
#ifdef MEX_CAPTURE_TEST59
namespace SafeSD {
static std::map<std::string,std::vector<uint8_t>> captureFiles59;
static unsigned sessionSerial59=0,epoch59=1;
static bool failCaptureSave59=false,writeLockedMock59=false;
bool captureWriteLocked59(){return writeLockedMock59;}
uint32_t captureEpoch59(){return epoch59;}
const char* captureError59(){return "Mock SD error";}
bool captureStart59(char* name,size_t cap){if(!mounted)return false;snprintf(name,cap,"SESSION_%04u",++sessionSerial59);return true;}
bool captureCheckSession59(const char* name){return mounted&&Capture59::session(name);}
bool captureSave59(const char* path,const uint8_t* b,size_t n){if(!mounted||failCaptureSave59||writeLockedMock59||!Capture59::path(path)||captureFiles59.count(path))return false;captureFiles59[path]=std::vector<uint8_t>(b,b+n);return true;}
bool captureInfo59(const char* path,uint64_t& size){if(!mounted||!captureFiles59.count(path))return false;size=captureFiles59[path].size();return true;}
bool captureDelete59(const char* path,uint64_t size){uint64_t n=0;if(!Capture59::path(path)||!captureInfo59(path,n)||n!=size)return false;return captureFiles59.erase(path)==1;}
bool captureList59(const char* path,Entry* out,unsigned limit,unsigned skip,unsigned& n,bool& complete){
    n=0;complete=false;if(!mounted)return false;
    if(!strcmp(path,Capture59::Root)){for(unsigned i=skip+1;i<=sessionSerial59&&n<limit;++i){snprintf(out[n].name,sizeof out[n].name,"SESSION_%04u",i);out[n].directory=true;out[n++].bytes=0;}}
    else{std::string prefix=std::string(path)+"/";for(auto& it:captureFiles59){if(it.first.compare(0,prefix.size(),prefix))continue;if(skip){--skip;continue;}if(n==limit)break;snprintf(out[n].name,sizeof out[n].name,"%s",it.first.c_str()+prefix.size());out[n].directory=false;out[n++].bytes=it.second.size();}}
    complete=n<limit;return true;
}
bool openRead(FIL& f,const char* path){uint64_t n=0;if(!captureInfo59(path,n))return false;f.length=n;f.pos=0;strcpy(f.path,path);return true;}
}
FRESULT f_read(FIL* f,void* p,UINT n,UINT* got){auto& b=SafeSD::captureFiles59[f->path];if(f->pos+n>b.size())return FR_DISK_ERR;memcpy(p,b.data()+f->pos,n);f->pos+=n;*got=n;return FR_OK;}
FRESULT f_close(FIL*){return FR_OK;}
#endif
static void saveFrame(const std::string& path){std::ofstream f(path,std::ios::binary);f<<"P6\n800 480\n255\n";for(auto v:frame){unsigned char a[]={uint8_t(((v>>11)&31)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};f.write((char*)a,3);}}
static void hexKey(char c){const char* keysHex="0123456789ABCDEF";auto p=strchr(keysHex,c);assert(p);int k=int(p-keysHex);tap(140+(k%4)*135,190+(k/4)*48);}
static void enterHex(const char* s){while(*s)hexKey(*s++);tap(350,400);}
static std::string unhex(const std::string& str){std::string r;for(size_t i=0;i+1<str.size();i+=2)r+=char(std::stoi(str.substr(i,2),nullptr,16));return r;}
static int bridge(bool basicFixture50=false){uint8_t rom[0x4000]={0,0,4,0x44,0,0,0x81,0x46};rom[0x146]=0x60;rom[0x147]=0xfe;assert(mex_init(rom,sizeof rom,0));powerOn=ready=true;static char tb[128*1024];static uint8_t sb[0x8000-0x900],sm[(0x8000-0x900+7)/8];textBuffer=tb;srecData=sb;seen=sm;static StudioDraft42::Free rec;studioRecord=&rec;studioStore.begin();studioScan();beginWeb();if(basicFixture50){entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");mex_pause();setView(ASM);}std::string line;while(std::getline(std::cin,line)){std::istringstream input(line);std::string method,path,body,cat,name,confirmation;std::getline(input,method,'\t');std::getline(input,path,'\t');std::getline(input,body,'\t');std::getline(input,cat,'\t');std::getline(input,name,'\t');std::getline(input,confirmation,'\t');web.headers.clear();web.headers["X-MEX-File-Action"]=String(confirmation);web.args.clear();web.args["plain"]=String(unhex(body));web.args["cat"]=String(unhex(cat));web.args["name"]=String(unhex(name));web.args["ref"]=String(unhex(cat));clockMs+=125;tape46Tick();web.call(path.c_str(),method=="POST"?HTTP_POST:HTTP_GET);if(ready&&!mex_is_stopped())mex_run(40000);std::cout<<web.code<<' '<<web.response.size()<<'\n'<<web.response<<std::flush;}return 0;}
int main(int argc,char**argv){if(argc>1&&!strcmp(argv[1],"--bridge50"))return bridge(true);if(argc>1&&!strcmp(argv[1],"--bridge"))return bridge();gfx::init(frame);std::string prefix=argc>1?argv[1]:"";if(!prefix.empty()&&prefix!="--rc36"&&prefix!="--rc37"&&prefix!="--rc38"&&prefix!="--rc39"&&prefix!="--rc40"&&prefix!="--rc41"&&prefix!="--rc42"&&prefix!="--rc43"&&prefix!="--rc44"&&prefix!="--rc45"&&prefix!="--rc46"&&prefix!="--rc47"&&prefix!="--rc48"&&prefix!="--rc50"&&prefix!="--rc51"&&prefix!="--rc52"&&prefix!="--rc53"&&prefix!="--rc54"&&prefix!="--rc55"&&prefix!="--rc56"&&prefix!="--rc57"&&prefix!="--rc58"&&prefix!="--rc59"&&prefix!="--rc60"){draw();saveFrame(prefix+"/power.ppm");}
 if(argc>2){romFile=argv[2];powerOn=true;assert(bootTutor());for(int i=0;i<2000;i++){mex_run(40000);int c;while((c=mex_receive())>=0)terminal.receive(c);if(strstr(terminal.line(terminal.last()),"TUTOR  1.3 >"))break;}bool found=false;for(uint32_t i=terminal.first();i<=terminal.last();i++)if(strstr(terminal.line(i),"TUTOR  1.3 >"))found=true;assert(found);puts("PASS authentic user-supplied TUTOR ROM boots to prompt on native Musashi (not P4 hardware)");if(!prefix.empty()){draw();saveFrame(prefix+"/home.ppm");}}
 else{uint8_t rom[0x4000]={0,0,4,0x44,0,0,0x81,0x46};rom[0x146]=0x60;rom[0x147]=0xfe;assert(mex_init(rom,sizeof rom,0));ready=powerOn=true;}
 static char freeBuf[128*1024];static uint8_t freeData[MEX_ASM_RAM],freeMask[MEX_ASM_MASK];textBuffer=freeBuf;srecData=freeData;seen=freeMask;
#ifdef MEX_CAPTURE_TEST59
 if(argc>1&&!strcmp(argv[1],"--rc59")){
    mex_pause();SafeSD::mounted=true;setView(SETTINGS);draw();assert(!captureOverlay59);
    tap(100,100);assert(settingsFamily462==1);tap(500,285);assert(settingsPage18==5);tap(100,360);assert(captureEnabled59&&!captureIndividual59&&!strcmp(captureSession59,"SESSION_0001"));
    setView(ASM);draw();assert(captureOverlay59);std::vector<uint16_t> expected(frame,frame+800*480);Capture59::patch(expected.data(),captureBackground59,true);
    Display::mockScanPending59=true;tap(680,25);Display::mockScanPending59=false;assert(captureCount59==1&&SafeSD::captureFiles59.count("/MEX68K/CAPTURES/SESSION_0001/0001_ASM.jpg"));
    puts("PASS RC59 R2 capture accepts normal pending LCD scanout of separate logical canvas");
    assert(JpegMock59::input.size()==Capture59::Raw&&!memcmp(expected.data(),JpegMock59::input.data(),Capture59::Raw));
    puts("PASS RC59 settings, session, 800x480 capture from actual TFT renderer; camera patch removed before mocked JPEG");
    setView(FILES);fileRoot(0);fileSetSort132(FileSort132::Original);selected=0;tap(500,430);assert(studioModal==17);draw();tap(680,25);assert(studioModal==17&&captureCount59==2&&SafeSD::captureFiles59.count("/MEX68K/CAPTURES/SESSION_0001/0002_FILES_DIALOG.jpg"));
    JpegMock59::fail=true;tap(680,25);assert(captureCount59==2&&captureResult59<0&&(strstr(captureDetail59,"JPEG encode")||strstr(captureDetail59,"Compression JPEG")));JpegMock59::fail=false;
    puts("PASS RC59 capture inside actual file dialog consumes tap without confirming; failed encode creates no image");
    tap(720,95);assert(!studioModal);captureStopUI59();assert(!captureEnabled59);assert(captureStartUI59(true));setView(HOME);draw();tap(680,25);assert(captureCount59==1&&SafeSD::captureFiles59.count("/MEX68K/CAPTURES/SESSION_0002/0001_HOME.jpg"));
    ++SafeSD::epoch59;tap(680,25);assert(!captureEnabled59&&SafeSD::captureFiles59.size()==3);
    puts("PASS RC59 individual mode and SD generation change stops old session");
    beginWeb();web.call("/captures",HTTP_GET);assert(web.code==200&&web.response.find("ZIP session")!=std::string::npos);web.args.clear();web.call("/captures/list",HTTP_GET);assert(web.code==200&&web.response.find("SESSION_0001")!=std::string::npos);
    web.args["session"]="SESSION_0001";web.call("/captures/list",HTTP_GET);assert(web.code==200&&web.response.find("0002_FILES_DIALOG.jpg")!=std::string::npos);
    web.args["name"]="0001_ASM.jpg";web.args["size"]="4";web.call("/captures/image",HTTP_GET);assert(web.code==200&&web.response.size()==4&&(uint8_t)web.response[0]==255);
    web.call("/captures/delete",HTTP_POST);assert(web.code==403&&SafeSD::captureFiles59.size()==3);web.headers["X-MEX-File-Action"]="confirmed";web.args["size"]="5";web.call("/captures/delete",HTTP_POST);assert(web.code==409);web.args["size"]="4";web.args["name"]="../Test.asm";web.call("/captures/delete",HTTP_POST);assert(web.code==409);web.args["name"]="0001_ASM.jpg";web.call("/captures/delete",HTTP_POST);assert(web.code==200&&SafeSD::captureFiles59.size()==2&&SafeSD::captureFiles59.count("/MEX68K/CAPTURES/SESSION_0001/0002_FILES_DIALOG.jpg"));
    puts("PASS RC59 Web routes list/download; deletion confirmation, stale size, traversal, and selective preservation (mock SD)");
    assert(Capture59::hit(623,25)&&Capture59::hit(717,47)&&!Capture59::hit(718,25));
    assert(Capture59::gesture(680,25,720,55)&&!Capture59::gesture(680,25,740,25)&&!Capture59::gesture(740,25,680,25));
    puts("PASS RC59 R4 wider capture touch target, drift tolerance, disjoint right menu");
    assert(captureStartUI59(false));setView(DEBUG);draw();
    cal.ax=cal.ay=1;cal.bx=cal.by=0;cal.swap=0;pressed=false;calibrating=false;
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={625,25};touchTick();
    Touch::next26.raw={620,55};touchTick();Touch::next26={};touchTick();assert(captureCount59==1);
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={730,25};touchTick();
    Touch::next26.raw={700,25};touchTick();Touch::next26={};touchTick();assert(captureCount59==1&&menu==2);menu=slide=0;draw();
    puts("PASS RC59 R4 real touch dispatcher accepts edge drift once, adjacent navigation still opens");
    SafeSD::failCaptureSave59=true;tap(680,25);
    assert(capturePending59&&capturePendingSize59==4&&captureCount59==1&&captureResult59<0);
    const auto* pending=capturePending59;tap(680,25);assert(capturePending59==pending&&captureCount59==1);
    SafeSD::writeLockedMock59=true;SafeSD::mounted=false;
    web.call("/captures/status",HTTP_GET);assert(web.code==200&&web.response.find("\"pendingBytes\":4")!=std::string::npos&&web.response.find("\"writeLocked\":true")!=std::string::npos);
    web.call("/captures/pending",HTTP_GET);assert(web.code==200&&web.response.size()==4&&(uint8_t)web.response[0]==255&&capturePending59==pending);
    web.headers.clear();web.call("/captures/pending/discard",HTTP_POST);assert(web.code==403&&capturePending59==pending);
    web.headers["X-MEX-File-Action"]="confirmed";web.call("/captures/pending/discard",HTTP_POST);assert(web.code==200&&!capturePending59);
    puts("PASS RC59 R4 failed SD capture retains JPEG in RAM, Web download without SD, confirmed discard only");
    return 0;
 }
#endif
 if(argc>1&&!strcmp(argv[1],"--rc60")){
    mex_pause();SafeSD::mounted=true;
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","KEYS.ASM"));
    assert(importBasic8("10 PRINT 3\n20 END\n"));
    for(bool basic:{false,true}){
        setView(basic?BASIC:ASM);auto* e=basic?syncBasicEditor34():freeEditor;assert(e);
        e->keyboard=false;editorMenu34=editorContext34=false;editorSetPage34(*e,0);draw();
        saveFrame(basic?"/tmp/rc60_basic_closed.ppm":"/tmp/rc60_asm_closed.ppm");
        const std::string source=e->draft.text;const auto pc=mex_reg(MEX_PC);
        tap(610,100);assert(e->keyboard&&source==e->draft.text);e->move(e->length());editorReveal34(*e);
        tap(40,245);const std::string digit=e->draft.text;assert(digit==source+"1");
        tap(250,420);assert(source==e->draft.text);tap(345,420);assert(digit==e->draft.text);
        tap(620,420);assert(std::string(e->draft.text)==digit+"\n");tap(250,420);assert(digit==e->draft.text);
        tap(50,420);assert(editorPage34(*e)==1);tap(50,420);assert(editorPage34(*e)==2);tap(50,420);assert(editorPage34(*e)==0);
        draw();saveFrame(basic?"/tmp/rc60_basic_open.ppm":"/tmp/rc60_asm_open.ppm");
        tap(610,100);assert(!e->keyboard&&digit==e->draft.text);tap(610,100);assert(e->keyboard);tap(740,420);assert(!e->keyboard&&mex_reg(MEX_PC)==pc);
        tap(730,100);assert(editorMenu34);tap(395,415);assert(!editorMenu34);
        // Ensure symbol and case pages retain access to every previously available character.
        for(unsigned page=0;page<4;++page){editorSetPage34(*e,page);for(unsigned i=0;i<40;++i){char buf[2];assert(editorKey34(*e,basic,i,buf));}}
        editorSetPage34(*e,0);
    }
    puts("PASS RC60 ASM/BASIC explicit keyboard, shared hit boxes, larger undo/redo, mode cycle, hide and unchanged CPU");
    setView(TERM);keyboard=false;termHelp=false;termAscii=false;termKeyPage31=0;recall133("");
    tap(550,75);assert(keyboard);tap(40,290);assert(!strcmp(input,"1"));tap(400,425);assert(!*input);tap(500,425);assert(!strcmp(input,"1"));
    tap(300,425);assert(termKeyPage31==1);tap(300,425);assert(termKeyPage31==2);tap(300,425);assert(termKeyPage31==0);
    draw();saveFrame("/tmp/rc60_term_open.ppm");tap(550,75);assert(!keyboard&&!strcmp(input,"1"));draw();saveFrame("/tmp/rc60_term_closed.ppm");
    puts("PASS RC60 TUTOR keyboard toggle, expanded undo/redo and symbol cycle preserve local input");
    setView(DEBUG);mex_pause();startRegEdit(MEX_D0);assert(editKind==EDIT_REG);
    const auto oldD0=mex_reg(MEX_D0);hexKey('A');assert(!strcmp(editDigits,"A"));
    tap(85,145);assert(!*editDigits);tap(220,145);assert(!strcmp(editDigits,"A"));
    tap(260,200);assert(!strcmp(editDigits,"A")); // gap between painted keys
    draw();saveFrame("/tmp/rc60_hex.ppm");tap(570,400);assert(editKind<0&&mex_reg(MEX_D0)==oldD0);
    puts("PASS RC60 hex keyboard enlarged undo/redo, ignored key gaps, cancel preserves register");
    openWork47(0,40);assert(!workLoaded47());const auto pc=mex_reg(MEX_PC);tapLearning47(410,385);tapLearning47(700,385);assert(mex_reg(MEX_PC)==pc&&!workConfirm47&&!workResult47[0]);
    draw();saveFrame("/tmp/rc60_academy_unprepared.ppm");
    puts("PASS RC60 Academy STEP and Check ignored before preparation");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc58")){
    mex_pause();SafeSD::mounted=true;setView(FILES);fileRoot(0);fileSetSort132(FileSort132::Original);selected=0;
    const auto writes=SafeSD::exports91;
    tap(500,430);assert(studioModal==17);strcpy(studioInput,"COPY.ASM");tap(600,200);assert(studioConfirm);
    listFiles();selected=0;tap(600,200);assert(!studioModal&&SafeSD::exports91==writes);
    tap(500,430);assert(studioModal==17);strcpy(studioInput,"COPY.ASM");tap(600,200);assert(studioConfirm);
    selected=1;tap(600,200);assert(!studioModal&&SafeSD::exports91==writes);
    selected=0;tap(500,430);strcpy(studioInput,"COPY.ASM");tap(600,200);tap(600,200);
    assert(!studioModal&&SafeSD::exports91==writes+1&&SafeSD::savedPath1322=="/MEX68K/asm/COPY.ASM");
    puts("PASS RC58 TFT Copy restored; stale catalogue/selection refused, fresh copy verified");
    fileRoot(3);selected=0;tap(500,430);assert(studioModal==19);strcpy(studioInput,"COPY.wav");tap(600,200);assert(studioConfirm);
    assert(mex_resume());tap(600,200);assert(studioModal==19&&SafeSD::extra143.empty());mex_pause();tap(600,200);
    assert(!studioModal&&SafeSD::size143("/MEX68K/tapes/COPY.wav")==154372);
    puts("PASS RC58 binary copy preserves confirmation during RUN and copies after STOP");
    fileRoot(3);selected=0;menuActionRC45(NavRC45::A::ManageFiles26);tap(100,240);assert(studioModal==23);
    strcpy(studioInput,"OTHER.wav");tap(600,200);assert(studioConfirm);selected=-1;tap(600,200);
    assert(!studioModal&&SafeSD::size143("/MEX68K/tapes/COPY.wav")==154372);
    puts("PASS RC58 rename refuses changed selection after confirmation");
    setView(DIAG);autosaveEnabled=true;tap(500,435);assert(!autosaveEnabled);tap(500,435);assert(!autosaveEnabled);
    puts("PASS RC58 legacy diagnostic toggle cannot enable automatic saves");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc57")){
    mex_pause();setView(DEBUG);debugPage9=3;draw();
    tap(500,130);assert(debugPage9==2);tap(700,135);assert(debugPage9==3);
    tap(589,335);assert(debugPage9==3);tap(650,335);assert(debugPage9==0);
    puts("PASS RC57 overview returns via actual All registers button; memory tab retains its action");
    const auto flags=mex_reg(MEX_SR);tap(97,360);assert(mex_reg(MEX_SR)==flags&&editKind==-1);
    tap(400,405);assert(editKind==-1);tap(666,360);assert(editKind==-1);
    tap(30,405);assert(editKind==EDIT_REG&&editTarget==MEX_USP);editKind=-1;
    tap(440,405);assert(editKind==EDIT_REG&&editTarget==MEX_SSP);editKind=-1;
    puts("PASS RC57 debugger rejects inter-button gaps and preserves USP/SSP edits");
    setView(FILES);strcpy(fileFolder,"/MEX68K/s19");entryCount=2;selected=0;
    strcpy(entries[0].name,"DEMO.BIN");entries[0].bytes=4;entries[0].directory=false;
    strcpy(entries[1].name,"OTHER.BIN");entries[1].bytes=4;entries[1].directory=false;
    const auto pc=mex_reg(MEX_PC);fileOpenTFT();assert(editKind==EDIT_BIN_BASE52);
    selected=1;enterHex("1400");assert(editKind==EDIT_BIN_BASE52&&mex_reg(MEX_PC)==pc);
    tap(550,400);selected=0;fileOpenTFT();enterHex("1400");assert(editKind==EDIT_BIN_ENTRY52);
    selected=1;enterHex("1400");assert(editKind==EDIT_BIN_ENTRY52&&mex_reg(MEX_PC)==pc);
    tap(550,400);selected=0;fileOpenTFT();enterHex("1400");enterHex("1400");
    assert(view==DEBUG&&mex_reg(MEX_PC)==0x1400&&mex_is_stopped());
    puts("PASS RC57 BIN stale selection refused at both stages; fresh selection loads");
    setView(TAPE);assert(tape46Refresh());assert(basicDraft.assign("10 PRINT 42\n"));
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(k46->rows==1);
    assert(tape46Play()&&tape46Play());assert(basicDraft.assign("10 PRINT 77\n"));
    clockMs+=30000;tape46Tick();assert(view==TAPE&&!tape46Busy()&&!k46->buffer&&strstr(basicDraft.text,"77"));
    puts("PASS RC57 K7 playback revision conflict retains newer draft and releases buffer");
    setView(ASM);assert(importFree("NOP\n","PERSONAL.ASM"));const auto beforeExample=mex_reg(MEX_PC);
    SafeSD::mounted=false;studioDialog(9);tap(300,425);assert(academyBuiltin57&&!studioConfirm);
    tap(60,150);assert(studioConfirm);tap(60,150);assert(!studioModal&&!strcmp(freeEditor->draft.text,studioExamples42[0].source)&&mex_reg(MEX_PC)==beforeExample);
    beginWeb();char cmd57[80];snprintf(cmd57,sizeof cmd57,"asm-replace56:%08lX:builtin:49",(unsigned long)asm32.revision);
    web.args["plain"]=String(cmd57);web.headers["X-MEX-File-Action"]="";web.call("/studio/action",HTTP_POST);assert(web.code==409);
    web.headers["X-MEX-File-Action"]="confirmed";web.call("/studio/action",HTTP_POST);assert(web.code==200&&!strcmp(freeEditor->draft.text,studioExamples42[73].source)&&mex_reg(MEX_PC)==beforeExample);
    SafeSD::mounted=true;
    puts("PASS RC57 explicit built-in Academy selection TFT/Web works without SD; confirmation and RAM isolation");
    setView(FILES);fileRoot(0);assert(mex_resume());tap(680,90);assert(studioModal==16);
    strcpy(studioInput,"child");tap(600,200);assert(studioModal==16&&!mex_is_stopped());
    tap(265,200);assert(mex_is_stopped()&&!strcmp(studioInput,"child"));tap(600,200);
    assert(!studioModal&&fileMode1321==3&&entryCount==1);
    puts("PASS RC57 search dialog requires explicit STOP and retains query; nested search succeeds");
    strcpy(programName,"Tiny BASIC 1.2");entryKnown=true;entryPC=0x900;setView(TERM);mex_resume();
    beginWeb();web.args["plain"]=String("NEW");recall133("LIST");
    web.call("/command",HTTP_POST);assert(web.code==409&&!transitionPending50&&mex_pending_input()==0);
    recall133("");serialBasicInput54('N');web.call("/command",HTTP_POST);
    assert(web.code==409&&!transitionPending50&&mex_pending_input()==0);
    recall133("NEW");terminalEnter8();assert(!transitionPending50&&mex_pending_input()==0&&inputLen==3);
    recall133("");clearSerialBasic54();web.call("/command",HTTP_POST);assert(web.code==202&&transitionPending50);
    tapTutorTransition47(400,365);assert(!transitionPending50&&mex_pending_input()==0);
    puts("PASS RC57 BASIC Web cannot interleave with pending TFT or USB input; NEW confirmation remains available");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc56")){
    const auto flash=resources.flash.count;
    mex_pause();SafeSD::mounted=true;
    setView(ASM);assert(importFree("NOP\n","KEEP.ASM"));
    setView(FILES);fileRoot(0);
    assert(entryCount==2&&entries[0].directory&&!strcmp(entries[0].name,"Nested")&&!entries[1].directory);
    tap(400,190);assert(!strcmp(fileFolder,"/MEX68K/asm/Nested")&&entryCount==1);
    tap(80,90);assert(!strcmp(fileFolder,"/MEX68K/asm"));
    tap(480,90);assert(fileSort132==FileSort132::Size&&entries[0].directory);
    tap(480,90);assert(fileSort132==FileSort132::Original&&!entries[0].directory);
    puts("PASS RC56 TFT sort modes and actual directory navigation");
    strcpy(fileFolder,"/SORTTEST");fileSetSort132(FileSort132::Name);
    assert(fileMore&&fileSkip==0&&entryCount==6);
    tap(270,430);assert(fileSkip==6&&entryCount==6&&fileMore);
    tap(270,430);assert(fileSkip==12&&entryCount==2&&!fileMore);
    tap(270,430);assert(fileSkip==12);tap(170,430);assert(fileSkip==6);
    puts("PASS RC56 TFT paging with explicit controls and end bounds");
    fileRoot(0);fileSetSort132(FileSort132::Original);selected=0;
    tap(375,430);assert(fileCatalogues1321&&fileCatalogues1321->lists[0].count==1);
    tap(60,430);assert(fileMode1321==1&&entryCount==1);
    tap(60,430);assert(fileMode1321==0);
    puts("PASS RC56 TFT favorite add and catalogue navigation");
    selected=0;fileOpenTFT();assert(editKind==EDIT_REPLACE);
    listFiles();selected=0;tap(390,220);
    assert(editKind==-1&&view==FILES&&!strcmp(freeEditor->draft.name,"KEEP.ASM"));
    fileOpenTFT();assert(editKind==EDIT_REPLACE);
    ++asm32.revision;tap(390,220);
    assert(editKind==-1&&view==FILES&&!strcmp(freeEditor->draft.name,"KEEP.ASM"));
    fileOpenTFT();assert(editKind==EDIT_REPLACE);tap(390,220);
    assert(view==ASM&&!strcmp(freeEditor->draft.name,"Test.asm"));
    puts("PASS RC56 stale file selection and draft revision reject confirmation; fresh confirmation opens file");
    setView(SETTINGS);autosaveEnabled=true;autosaveToggle18();assert(!autosaveEnabled&&resources.flash.count==flash);
    beginWeb();web.args["plain"]=String("autosave-toggle17");web.call("/studio/action",HTTP_POST);assert(web.code==200&&!autosaveEnabled&&resources.flash.count==flash);
    puts("PASS RC56 obsolete autosave controls cannot enable writes on TFT or Web");
    setView(ASM);assert(importFree("RTS\n","SECOND.ASM"));
    setView(FILES);fileRoot(0);fileSetSort132(FileSort132::Original);
    const auto pc=mex_reg(MEX_PC);
    auto post56=[&](const char* command,bool confirmed){web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command);web.call("/studio/action",HTTP_POST);return web.code;};
    char cmd[96];snprintf(cmd,sizeof cmd,"files-open:%lX:0",(unsigned long)fileRevision);
    assert(post56(cmd,true)==409);
    snprintf(cmd,sizeof cmd,"files-open56:%08lX:%08lX:%lX:0",(unsigned long)asm32.revision+1,(unsigned long)basicDraft.revision,(unsigned long)fileRevision);
    assert(post56(cmd,true)==409);
    snprintf(cmd,sizeof cmd,"files-open56:%08lX:%08lX:%lX:0",(unsigned long)asm32.revision,(unsigned long)basicDraft.revision,(unsigned long)fileRevision);
    assert(post56(cmd,false)==409&&!strcmp(freeEditor->draft.name,"SECOND.ASM"));
    assert(post56(cmd,true)==200&&view==ASM&&!strcmp(freeEditor->draft.name,"Test.asm")&&mex_reg(MEX_PC)==pc);
    puts("PASS RC56 Web source open rejects old protocol, stale revisions and missing confirmation; valid open retains RAM");
    assert(importFree("RTS\n","DRAFT56.ASM"));
    assert(post56("example-open:00",true)==409&&post56("slot-open:0",true)==409);
    snprintf(cmd,sizeof cmd,"asm-replace56:%08lX:example:00",(unsigned long)asm32.revision+1);
    assert(post56(cmd,true)==409);
    snprintf(cmd,sizeof cmd,"asm-replace56:%08lX:example:00",(unsigned long)asm32.revision);
    assert(post56(cmd,false)==409&&!strcmp(freeEditor->draft.name,"DRAFT56.ASM"));
    assert(post56(cmd,true)==200&&view==ASM&&strcmp(freeEditor->draft.name,"DRAFT56.ASM")&&mex_reg(MEX_PC)==pc);
    puts("PASS RC56 ASM example and legacy library commands protect dirty draft; explicit revision opens example without CPU mutation");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc55")){
    const uint8_t bytes[]={0x70,0x04,0x60,0xfe};
    assert(mex_load(0x1400,bytes,sizeof bytes,0x1400));mex_pause();
    const auto pc=mex_reg(MEX_PC);const auto flash=resources.flash.count;
    beginWeb();SafeSD::mounted=true;
    auto post=[&](const std::string& command,const char* path="/studio/action",bool confirmed=true){
        web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command.c_str());web.call(path,HTTP_POST);return web.code;
    };
    setView(ASM);assert(importFree("ORG $1400\nNOP\n","OLD.ASM"));
    studioDialog(1);strcpy(studioInput,"NEW.ASM");tap(700,420);
    assert(studioModal==18&&draftAction55==DraftAction55::NewAsm&&!strcmp(freeEditor->draft.name,"OLD.ASM"));
    tap(720,100);assert(!studioModal&&draftAction55==DraftAction55::None&&!strcmp(freeEditor->draft.name,"OLD.ASM"));
    puts("PASS RC55 ASM save-before-new cancel retains original draft");
    studioDialog(1);strcpy(studioInput,"NEW.ASM");tap(700,420);strcpy(studioInput,"OLD55.ASM");
    SafeSD::mounted=false;tap(600,200);assert(studioModal==18&&draftAction55==DraftAction55::NewAsm&&!strcmp(freeEditor->draft.name,"OLD.ASM"));
    SafeSD::mounted=true;tap(600,200);assert(!studioModal&&draftAction55==DraftAction55::None&&!strcmp(freeEditor->draft.name,"NEW.ASM"));
    assert(SafeSD::savedPath1322=="/MEX68K/asm/OLD55.ASM"&&SafeSD::savedData1322=="ORG $1400\nNOP\n");
    assert(mex_reg(MEX_PC)==pc&&mex_peek(0x1401)==4&&resources.flash.count==flash);
    puts("PASS RC55 ASM save-before-new retries SD failure then creates only after verified save; RAM and Flash unchanged");
    setView(BASIC);assert(basicDraft.assign("10 PRINT 55\n"));basicNewIdentity32("OLD.BAS");
    menuActionRC45(NavRC45::Action::NewBasic);assert(basicPanel30==11);tap(400,420);
    assert(!basicPanel30&&draftAction55==DraftAction55::None&&strstr(basicDraft.text,"55"));
    menuActionRC45(NavRC45::Action::NewBasic);tap(400,220);assert(studioModal==18);strcpy(studioInput,"OLD55.BAS");tap(600,200);
    assert(!studioModal&&!basicDraft.text[0]&&draftAction55==DraftAction55::None&&SafeSD::savedPath1322=="/MEX68K/basic/OLD55.BAS"&&SafeSD::savedData1322=="10 PRINT 55\n");
    assert(mex_reg(MEX_PC)==pc&&mex_peek(0x1401)==4&&resources.flash.count==flash);
    puts("PASS RC55 BASIC menu New offers cancel/save/continue and preserves RAM; verified SD save before clear");
    assert(basicDraft.assign("10 PRINT 66\n"));basicNewIdentity32("EDIT.BAS");basicPanel30=3;tap(50,130);
    assert(basicPanel30==11&&draftAction55==DraftAction55::ExampleBasic&&strstr(basicDraft.text,"66"));tap(400,420);assert(strstr(basicDraft.text,"66"));
    basicPanel30=1;tap(100,250);assert(basicPanel30==11&&draftAction55==DraftAction55::LegacyBasic);tap(400,420);assert(strstr(basicDraft.text,"66"));
    puts("PASS RC55 BASIC example and legacy open require confirmation for unsaved draft");
    assert(post("basic-new")==409&&strstr(basicDraft.text,"66"));
    char cmd[160];snprintf(cmd,sizeof cmd,"basic-replace55:%08lX:new",(unsigned long)basicDraft.revision+1);assert(post(cmd)==409);
    snprintf(cmd,sizeof cmd,"basic-replace55:%08lX:new",(unsigned long)basicDraft.revision);assert(post(cmd,"/studio/action",false)==409);
    assert(strstr(basicDraft.text,"66"));assert(post(cmd)==200&&!basicDraft.text[0]);
    puts("PASS RC55 BASIC Web replacement rejects legacy/stale/unconfirmed request then accepts exact revision");
    assert(basicDraft.assign("10 PRINT 77\n"));snprintf(cmd,sizeof cmd,"REV %u\n10 PRINT 88\n",basicDraft.revision);
    assert(post(cmd,"/basic/source",false)==409&&strstr(basicDraft.text,"77"));assert(post(cmd,"/basic/source")==200&&strstr(basicDraft.text,"88"));
    puts("PASS RC55 BASIC Web source synchronization requires explicit confirmation on dirty replacement");
    setView(ASM);assert(importFree("NOP\n","SYNC.ASM"));snprintf(cmd,sizeof cmd,"TAPE-SYNC:%08lX\nOTHER.ASM\nRTS\n",(unsigned long)asm32.revision);
    assert(post(cmd,"/studio/source",false)==409&&!strcmp(freeEditor->draft.name,"SYNC.ASM"));assert(post(cmd,"/studio/source")==200&&!strcmp(freeEditor->draft.name,"OTHER.ASM"));
    puts("PASS RC55 legacy cassette sync cannot bypass explicit confirmation");
    assert(mex_reg(MEX_PC)==pc&&mex_peek(0x1401)==4&&resources.flash.count==flash);
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc54")){
    const uint8_t loop[]={0x70,0x04,0x60,0xfe};
    char s19[128];size_t n=0;
    assert(Cassette46::srec(s19,sizeof s19,n,'1',0x1400,loop,4));
    assert(Cassette46::srec(s19,sizeof s19,n,'9',0x1400,nullptr,0));
    auto install=[&](){assert(loadS1951(s19,"KEEP.S19",true));assert(protectedObject52());};
    auto basic=[&](){resetTutor(true);mex_pause();assert(mex_load(0x900,loop,sizeof loop,0x900));entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");terminal.reset();terminal.receive('>');termAscii=true;setView(TERM);assert(!termAscii&&mex_resume());};
    beginWeb();SafeSD::mounted=true;
    auto post=[&](const std::string& command,const char* path="/studio/action",bool confirmed=true){
        web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command.c_str());web.call(path,HTTP_POST);return web.code;
    };
    auto record=[&](unsigned bank){tapTutorTransition47(400,220);assert(machineSaving52&&view==TAPE);assert(tape46SelectCassette(bank));k46->fast=true;assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();};
    basic();toggleTermMode31();assert(!termAscii);assert(post("term-mode")==409&&!termAscii);assert(post("","/term/enter")==409);
    assert(post("NEW:RUN","/command")==409&&mex_pending_input()==0);
    puts("PASS RC54 BASIC line-mode mandatory on TFT/Web; raw CR and ambiguous NEW refused");
    termAscii=true;termKey8('N');termKey8('E');termKey8('W');assert(!termAscii&&mex_pending_input()==0&&strcmp(input,"NEW")==0);
    terminalEnter8();assert(transitionPending50&&transition50==Transition50::BasicNew&&mex_pending_input()==0);tapTutorTransition47(400,350);assert(!transitionPending50&&strcmp(input,"NEW")==0&&basicActive());
    puts("PASS RC54 TFT raw-mode fallback cannot bypass NEW and cancel retains typed line");
    inputLen=0;input[0]=0;for(int c:std::string("nEw\r"))serialBasicInput54(c);
    assert(transitionPending50&&transition50==Transition50::BasicNew&&mex_pending_input()==0);tapTutorTransition47(400,350);assert(basicActive()&&mex_pending_input()==0);
    for(int c:std::string("NEW\r"))serialBasicInput54(c);tapTutorTransition47(400,285);assert(!transitionPending50&&mex_pending_input()==4);
    puts("PASS RC54 USB serial NEW is line-buffered; cancel preserves RAM, explicit discard sends exactly four bytes");
    basic();for(int i=0;i<130;++i)serialBasicInput54('N');serialBasicInput54('\r');assert(mex_pending_input()==0);
    for(int c:std::string("NE"))serialBasicInput54(c);setView(BASIC);setView(TERM);for(int c:std::string("W\r"))serialBasicInput54(c);assert(!transitionPending50&&mex_pending_input()==2);
    puts("PASS RC54 USB overflow discarded atomically and partial lines do not cross Studio transitions");
    basic();assert(post("NEW","/command")==202&&transitionPending50);assert(post("RUN","/command")==409&&mex_pending_input()==0);tapTutorTransition47(400,350);assert(mex_pending_input()==0);
    puts("PASS RC54 competing terminal command rejected while confirmation pending");
    install();setView(ASM);assert(importFree("ORG $1600\nMOVEQ #9,D0\nBRA.S *\n","NEXT.ASM"));
    tap(100,420);assert(freeResult.bytes==4&&mex_reg(MEX_PC)==0x1400);
    tap(300,420);assert(transitionPending50&&transition50==Transition50::AsmLoad&&mex_peek(0x1401)==4);
    tapTutorTransition47(400,350);assert(view==ASM&&mex_peek(0x1401)==4);
    tap(300,420);tapTutorTransition47(400,285);assert(view==ASM&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1600&&mex_peek(0x1601)==9);
    puts("PASS RC54 explicit TFT Assemble / Load distinct from Run; cancel and confirmed stopped load verified");
    install();setView(ASM);assert(importFree("ORG $1600\nNOP\nBRA.S *\n","DRAFT.ASM"));
    assert(post("asm-load")==202&&transition50==Transition50::AsmLoad);tapTutorTransition47(400,220);assert(machineSaving52&&view==TAPE);
    const auto rev=asm32.revision;char cmd[256];snprintf(cmd,sizeof cmd,"BUILD:%08lX\nOTHER.ASM\nORG $1600\nNOP\n",(unsigned long)rev);
    assert(post(cmd,"/studio/native33")==409&&asm32.revision==rev&&machineSaving52);
    assert(post("REPLACE\nNOP\n","/studio/source")==409&&machineSaving52);
    assert(tape46CommandKey(3)&&!transitionPending50&&view==ASM&&mex_peek(0x1401)==4);
    puts("PASS RC54 legacy ASM load protected and HTTP draft replacement blocked while K7 save pending");
    assert(post("REPLACE\nNOP\n","/studio/source")==409&&asm32.revision==rev);
    snprintf(cmd,sizeof cmd,"REPLACE54:%08lX\nWEB.ASM\nORG $1600\nNOP\n",(unsigned long)(rev+1));assert(post(cmd,"/studio/source")==409);
    snprintf(cmd,sizeof cmd,"REPLACE54:%08lX\nWEB.ASM\nORG $1600\nNOP\n",(unsigned long)rev);
    assert(post(cmd,"/studio/source",false)==409&&asm32.revision==rev);
    assert(post(cmd,"/studio/source")==200&&!strcmp(freeEditor->draft.name,"WEB.ASM")&&asm32.revision!=rev&&mex_peek(0x1401)==4);
    puts("PASS RC54 source sync requires matching revision and explicit confirmation; live machine retained");
    auto rev2=asm32.revision;snprintf(cmd,sizeof cmd,"BUILD:%08lX\nBUILD.ASM\nORG $1600\nMOVEQ #5,D0\n",(unsigned long)rev2);
    assert(post(cmd,"/studio/native33",false)==409&&asm32.revision==rev2);assert(post(cmd,"/studio/native33")==200&&asm32.revision!=rev2&&mex_peek(0x1401)==4);
    puts("PASS RC54 native build cannot overwrite dirty draft without confirmation");
    install();assert(mex_poke(0x1401,0x55));debugPage9=3;tap(250,460);assert(transition50==Transition50::Replay&&transitionMachine52);tap(400,350);assert(mex_peek(0x1401)==0x55);
    tap(250,460);record(1);assert(!transitionPending50&&view==DEBUG&&mex_peek(0x1401)==4&&SafeSD::tapeFiles46.size()==1);
    puts("PASS RC54 replay archives actual loaded machine code before restoring entry snapshot");
    install();assert(checkpointSave17());assert(mex_poke(0x1401,0x44));assert(post("checkpoint-restore17")==202&&transition50==Transition50::Checkpoint);tap(400,350);assert(mex_peek(0x1401)==0x44);
    assert(post("checkpoint-restore17")==202);record(2);assert(!transitionPending50&&mex_peek(0x1401)==4&&SafeSD::tapeFiles46.size()==2);
    puts("PASS RC54 volatile checkpoint restore shares K7 save and cancel with TFT/Web");
    install();const size_t size=mex_checkpoint_file_size19();std::vector<uint8_t> image(size);assert(mex_checkpoint_export19(image.data(),size));
    auto upload=[&](){assert(post("checkpoint19:import")==200);std::string token=web.response.substr(0,8);const char* hx="0123456789abcdef";for(size_t i=0;i<size;i+=CheckpointChunk19){char addr[16];snprintf(addr,sizeof addr,"%lX",(unsigned long)i);std::string q="checkpoint19:write:"+token+":"+addr+":";for(size_t j=i;j<std::min(size,i+CheckpointChunk19);++j){q+=hx[image[j]>>4];q+=hx[image[j]&15];}assert(post(q)==200);}return token;};
    auto token=upload();assert(mex_poke(0x1500,0x7b));assert(post("checkpoint19:commit:"+token)==409&&!checkpointBuffer19&&mex_peek(0x1500)==0x7b);
    puts("PASS RC54 complete portable checkpoint upload detects changed RAM even with unchanged PC/cycles");
    token=upload();assert(mex_set_debug_register(MEX_D0,0xabcdef01));assert(post("checkpoint19:commit:"+token)==409&&!checkpointBuffer19&&mex_reg(MEX_D0)==0xabcdef01);
    puts("PASS RC54 complete checkpoint upload detects changed register even with unchanged PC/cycles");
    token=upload();assert(post("checkpoint19:commit:"+token)==200&&!checkpointBuffer19&&mex_peek(0x1500)!=0x7b&&mex_reg(MEX_D0)!=0xabcdef01&&!entryKnown);
    puts("PASS RC54 unchanged live image permits verified checkpoint commit; old provenance invalidated");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc53")){
    const uint8_t bytes[]={0x70,0x04,0x60,0xfe}; char s19[128];size_t n=0;
    assert(Cassette46::srec(s19,sizeof s19,n,'1',0x1400,bytes,4));
    assert(Cassette46::srec(s19,sizeof s19,n,'9',0x1400,nullptr,0));
    auto install=[&](){assert(loadS1951(s19,"KEEP.S19",true));assert(protectedObject52());};
    install();SafeSD::mounted=true;beginWeb();
    auto post=[&](const char* command,const char* path="/studio/action"){
      web.headers["X-MEX-File-Action"]="confirmed";web.args["plain"]=String(command);web.call(path,HTTP_POST);return web.code;
    };
    auto record=[&](unsigned bank){tapTutorTransition47(400,220);assert(machineSaving52&&view==TAPE);assert(tape46SelectCassette(bank));k46->fast=true;assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();};
    off();assert(powerOn&&transitionMachine52&&transition50==Transition50::PowerOff);tapTutorTransition47(400,350);assert(powerOn&&view==DEBUG&&mex_peek(0x1401)==4);
    puts("PASS RC53 POWER OFF cancel retains machine code");
    restart50();assert(transitionMachine52&&transition50==Transition50::Restart);SafeSD::mounted=false;tapTutorTransition47(400,220);assert(ESP.restarts==0&&!transitionPending50&&mex_peek(0x1401)==4);SafeSD::mounted=true;
    puts("PASS RC53 restart missing SD cannot restart machine");
    assert(post("reset")==202&&transitionMachine52);tapTutorTransition47(400,350);assert(protectedObject52()&&mex_peek(0x1401)==4);
    assert(post("reset")==202);record(1);assert(!transitionPending50&&view==TERM&&!entryKnown&&SafeSD::tapeFiles46.size()==1);
    puts("PASS RC53 reset through Web archives loaded RAM first");
    install();assert(importFree("ORG $1600\nMOVEQ #9,D0\nBRA.S *\n","NEXT.ASM"));setView(ASM);tap(650,420);assert(transitionPending50&&transitionMachine52&&mex_peek(0x1401)==4);tapTutorTransition47(400,350);assert(view==ASM&&protectedObject52());
    tap(650,420);assert(transitionPending50);record(2);assert(view==DEBUG&&mex_reg(MEX_PC)==0x1600&&asm32.matches()&&SafeSD::tapeFiles46.size()==2);
    puts("PASS RC53 native ASM TFT replacement offers archive and resumes after recording");
    install();assert(importFree("ORG $1600\nMOVEQ #6,D0\nBRA.S *\n","WEB.ASM"));assert(freeBuild(false));uint32_t h=2166136261u;for(const unsigned char* q=(const unsigned char*)freeEditor->draft.text;*q;++q)h=(h^*q)*16777619u;char req[80];snprintf(req,sizeof req,"PREPARE:%08lX:%08lX",(unsigned long)asm32.revision,(unsigned long)h);setView(ASM);
    assert(post(req,"/studio/native33")==202&&transitionMachine52);tapTutorTransition47(400,350);assert(mex_peek(0x1401)==4);assert(post(req,"/studio/native33")==202);tapTutorTransition47(400,285);assert(view==DEBUG&&mex_reg(MEX_PC)==0x1600&&mex_peek(0x1601)==6);
    puts("PASS RC53 Web native ASM replacement shares transition and validates real code");
    install();std::string draft=freeEditor->draft.text;learnHome47();openWork47(0,0);assert(workRequest51()&&transitionMachine52);tapTutorTransition47(400,350);assert(view==LEARN&&mex_peek(0x1401)==4);assert(workRequest51());record(3);assert(view==LEARN&&workIntact47()&&draft==freeEditor->draft.text);
    puts("PASS RC53 protected workshop archives machine and retains personal source");
    install();setView(TAPE);assert(tape46SelectCassette(2)&&k46->rows==1);assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(transitionMachine52&&transitionPending50&&mex_peek(0x1401)==4);tapTutorTransition47(400,350);assert(view==TAPE&&protectedObject52());
    puts("PASS RC53 machine K7 playback does not silently replace tracked RAM");
    install();assert(post("checkpoint19:import")==200&&checkpointBuffer19);assert(mex_set_debug_register(MEX_PC,0x1402));checkpointTick19();assert(!checkpointBuffer19);assert(mex_reg(MEX_PC)==0x1402);
    puts("PASS RC53 stale PC checkpoint upload discarded when PC changes");
    install();assert(basicDraft.assign("10 PRINT 5\n"));setView(BASIC);assert(basicAction51(Transition50::BasicRun,true)&&transitionMachine52);tapTutorTransition47(400,285);assert(!basicWaitTutor38&&!basicSending&&protectedObject52()&&mex_peek(0x1401)==4&&mex_is_stopped());
    puts("PASS RC53 BASIC launch refuses missing historical ROM without losing code");
    assert(basicAction51(Transition50::BasicLoad,true)&&transitionMachine52);tapTutorTransition47(400,285);assert(!basicWaitTutor38&&!basicSending&&protectedObject52()&&mex_peek(0x1401)==4);
    puts("PASS RC53 BASIC load also requires confirmation and missing ROM retains machine code");
    install();off();record(4);assert(!powerOn&&!transitionPending50&&SafeSD::tapeFiles46.size()==4);
    puts("PASS RC53 verified machine recording resumes POWER OFF");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc52")){
    const uint8_t one[]={0x70,0x01,0x60,0xfe}, two[]={0x70,0x02,0x60,0xfe};
    const auto oldgen=mex_image_generation52();
    assert(mex_load(0x1400,one,sizeof one,0x1400));mex_pause();entryKnown=true;entryPC=0x1400;strcpy(programName,"SAME.ASM");setView(DEBUG);
    assert(mex_image_generation52()!=oldgen&&checkpointSave17()&&checkpointCompatible52());
    assert(mex_poke(0x1401,9)&&checkpointRestore17(true)&&mex_peek(0x1401)==1);
    assert(mex_load(0x1400,two,sizeof two,0x1400));mex_pause();
    assert(!checkpointCompatible52()&&!checkpointRestore17(true)&&mex_peek(0x1401)==2);
    puts("PASS RC52 same-name same-entry reload cannot restore previous checkpoint; ordinary RAM mutation remains restorable");
    assert(checkpointSave17());auto gen=mex_image_generation52();assert(!mex_load(0x8000,two,sizeof two,0x8000));assert(gen==mex_image_generation52()&&checkpointCompatible52());
    puts("PASS RC52 rejected load does not invalidate current checkpoint");
    size_t n=0;char s19[256];assert(Cassette46::srec(s19,sizeof s19,n,'1',0x1400,one,4));assert(Cassette46::srec(s19,sizeof s19,n,'1',0x1600,two,4));assert(Cassette46::srec(s19,sizeof s19,n,'9',0x1400,nullptr,0));
    assert(loadS1951(s19,"SPARSE.S19",true)&&objectKnown52()&&tape46KnownObject52());
    assert(mex_poke(0x1401,0x44)&&mex_poke(0x1500,0x77));forgetRam32();
    char output[256];size_t out=0;assert(tape46Machine(output,sizeof output,out));
    SRecordImage image{};const char* error=nullptr;assert(parseSRecord(output,srecData,seen,MEX_ASM_RAM,image,error));
    assert(srecData[0x1401-MEX_ASM_BASE]==0x44&&srecData[0x1601-MEX_ASM_BASE]==2);
    assert(!(seen[(0x1500-MEX_ASM_BASE)>>3]&(1u<<((0x1500-MEX_ASM_BASE)&7))));
    puts("PASS RC52 sparse S19 archive reads actual RAM modifications and excludes unloaded gaps");
    SafeSD::mounted=true;openTutorTape461(true);assert(view==TAPE&&!k46->manualRange&&k46->dialog==0);assert(tape46SelectCassette(2));k46->fast=true;
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(view==DEBUG&&SafeSD::tapeFiles46.size()==1);
    puts("PASS RC52 debugger K7 machine archive completes and returns to debugger");
    setView(FILES);strcpy(fileFolder,"/MEX68K/s19");entryCount=1;selected=0;strcpy(entries[0].name,"DEMO.BIN");entries[0].bytes=4;entries[0].directory=false;
    const auto previous=mex_reg(MEX_PC);fileOpenTFT();assert(editKind==EDIT_BIN_BASE52);enterHex("1400");assert(editKind==EDIT_BIN_ENTRY52);enterHex("1401");assert(editKind==EDIT_BIN_ENTRY52&&mex_reg(MEX_PC)==previous);
    tap(200,400);enterHex("1400");assert(transitionPending50&&transitionMachine52&&mex_peek(0x1401)==0x44);tapTutorTransition47(400,285);assert(view==DEBUG&&editKind==-1&&mex_reg(MEX_PC)==0x1400&&mex_peek(0x1401)==7&&objectKnown52());
    puts("PASS RC52 TFT BIN: explicit base and entry, odd entry refused, valid import loads stopped CPU");
    assert(mex_resume());mex_run(100);assert(mex_reg(MEX_D0)==7);mex_pause();
    puts("PASS RC52 imported BIN executes real MOVEQ on Musashi");
    setView(FILES);strcpy(fileFolder,"/MEX68K/s19");entryCount=1;selected=0;strcpy(entries[0].name,"DEMO.BIN");entries[0].bytes=4;entries[0].directory=false;
    fileOpenTFT();enterHex("1400");++fileRevision;tap(200,400);enterHex("1400");assert(editKind==EDIT_BIN_ENTRY52&&view==FILES);tap(550,400);assert(editKind==-1);
    puts("PASS RC52 TFT BIN rejects stale file revision and permits cancellation");
    assert(!binRange52(10241,0x1400,0x1400)&&!binRange52(4,0x7ffe,0x7ffe)&&!binRange52(4,0x1400,0x1404));
    puts("PASS RC52 BIN rejects oversized, out-of-RAM and out-of-image entry");
    beginWeb();setView(DEBUG);
    auto post=[&](const char* command,bool confirmed=true,const char* path="/studio/action"){
        web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command);web.call(path,HTTP_POST);return web.code;
    };
    auto resolve=[&](const char* choice){char req[80];snprintf(req,sizeof req,"transition51:%s:%08lX",choice,(unsigned long)transitionToken51);return post(req);};
    assert(post(s19,false,"/studio/load")==409&&!transitionPending50);
    assert(post(s19,true,"/studio/load")==202&&transitionMachine52&&mex_peek(0x1401)==7);
    assert(resolve("cancel")==200&&!transitionPending50&&mex_peek(0x1401)==7&&view==DEBUG);
    puts("PASS RC52 Web machine replacement explicit token and cancellation preserve RAM");
    assert(post(s19,true,"/studio/load")==202);SafeSD::mounted=false;assert(resolve("save")==409&&!transitionPending50&&mex_peek(0x1401)==7);SafeSD::mounted=true;
    puts("PASS RC52 missing SD cancels staged machine replacement");
    assert(post(s19,true,"/studio/load")==202&&resolve("save")==200&&machineSaving52&&view==TAPE);
    assert(!tape46SetRange(0x1400,0x1401,0x1400));assert(tape46SelectCassette(3));assert(tape46ToggleProtect461()&&tape46ToggleProtect461());assert(!tape46Record());
    assert(tape46CommandKey(3)&&!transitionPending50&&view==DEBUG&&mex_peek(0x1401)==7);
    puts("PASS RC52 protected cassette and STOP preserve installed machine object");
    assert(post(s19,true,"/studio/load")==202&&resolve("save")==200);assert(tape46SelectCassette(4));k46->fast=true;
    SafeSD::failTapeCommit50=true;assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();SafeSD::failTapeCommit50=false;
    assert(!transitionPending50&&view==DEBUG&&mex_peek(0x1401)==7);
    puts("PASS RC52 failed machine K7 commit cancels replacement");
    assert(post(s19,true,"/studio/load")==202&&resolve("save")==200);assert(tape46SelectCassette(4));k46->fast=true;
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();
    assert(!transitionPending50&&view==DEBUG&&mex_peek(0x1401)==1&&mex_peek(0x1601)==2);
    puts("PASS RC52 verified machine K7 commit resumes staged S19 replacement");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc51")){
    // Synthetic interpreter fixture: real MC68000 RAM and CPU, not historical Tiny BASIC.
    const uint8_t loop[]={0x60,0xfe};
    auto activate=[&](View v){resetTutor(true);mex_pause();assert(mex_load(0x900,loop,sizeof loop,0x900));entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");terminal.reset();terminal.receive('>');inputLen=0;input[0]=0;setView(v);assert(mex_poke(0x1400,0x5a));};
    beginWeb();SafeSD::mounted=true;
    auto post=[&](const char* command,bool confirmed=true,const char* path="/studio/action"){
        web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command);web.call(path,HTTP_POST);return web.code;
    };
    auto resolve=[&](const char* choice,uint32_t token,bool confirmed=true){char req[80];snprintf(req,sizeof req,"transition51:%s:%08lX",choice,(unsigned long)token);return post(req,confirmed);};
    activate(BASIC);assert(basicDraft.assign("10 PRINT 99\n"));
    char req[80];snprintf(req,sizeof req,"basic-load32:%08lX",(unsigned long)basicDraft.revision);
    assert(post(req,false)==409);assert(post(req)==202&&transitionPending50&&transition50==Transition50::BasicLoad);
    const auto token=transitionToken51;assert(resolve("discard",token+1)==409&&resolve("discard",token,false)==409&&mex_peek(0x1400)==0x5a);
    assert(post("nav:2")==409&&resolve("cancel",token)==200&&!transitionPending50&&view==BASIC&&basicActive()&&mex_pending_input()==0);
    puts("PASS RC51 shared BASIC load dialogue: token, confirmation, competing navigation and cancellation");
    assert(post(req)==202);assert(basicDraft.assign("10 PRINT 88\n"));assert(resolve("discard",transitionToken51)==409&&basicActive()&&!basicSending&&mex_pending_input()==0);
    puts("PASS RC51 stale BASIC revision refuses NEW without touching RAM");
    activate(BASIC);assert(basicAction51(Transition50::BasicLoad,true));assert(resolve("discard",transitionToken51)==200&&basicSending&&basicPhase32==BasicPhase32::New&&mex_pending_input()>0);
    puts("PASS RC51 confirmed BASIC replacement sends NEW only after decision (synthetic interpreter)");
    activate(TERM);strcpy(input," new ");inputLen=strlen(input);terminalEnter8();assert(transitionPending50&&transition50==Transition50::BasicNew&&mex_pending_input()==0);
    assert(resolve("cancel",transitionToken51)==200&&strcmp(input," new ")==0&&basicActive());
    terminalEnter8();assert(resolve("discard",transitionToken51)==200&&mex_pending_input()>0&&!inputLen);
    puts("PASS RC51 typed line-mode NEW: cancel retains text and RAM; discard transmits command");
    activate(TERM);assert(mex_resume());assert(post("NEW",true,"/command")==202&&transition50==Transition50::BasicNew);assert(resolve("cancel",transitionToken51)==200&&mex_pending_input()==0);
    puts("PASS RC51 Web line-mode NEW uses same protected transition");
    activate(ASM);char s19[256];size_t n=0;const uint8_t code[]={0x70,0x07,0x60,0xfe};
    assert(K46::srec(s19,sizeof s19,n,'1',0x1400,code,sizeof code)&&K46::srec(s19,sizeof s19,n,'9',0x1400,nullptr,0));
    assert(post(s19,false,"/studio/load")==409);assert(post("S1051400000000",true,"/studio/load")==409&&!transitionS1951&&!transitionPending50);
    assert(post(s19,true,"/studio/load")==202&&transitionS1951&&mex_peek(0x1400)==0x5a);
    assert(resolve("cancel",transitionToken51)==200&&!transitionS1951&&basicActive()&&mex_peek(0x1400)==0x5a);
    puts("PASS RC51 S19 invalid checksum and cancel leave RAM unchanged, staged buffer released");
    assert(post(s19,true,"/studio/load")==202);assert(resolve("discard",transitionToken51)==200&&!basicActive()&&!transitionS1951&&view==DEBUG&&mex_reg(MEX_PC)==0x1400&&mex_peek(0x1400)==0x70);
    assert(mex_step(false));mex_run(100);assert(mex_reg(MEX_D0)==7);
    puts("PASS RC51 confirmed Web S19 loads verified bytes and executes real MOVEQ");
    // Model LIST output using same parser and ordinary transfer tick with drained input queue.
    activate(ASM);assert(post(s19,true,"/studio/load")==202);captureTransition47=true;
    setView(TERM);assert(mex_resume());captureBytes47=captureLast47=0;basicWire[0]=0;basicSending=true;basicPhase32=BasicPhase32::Capture47;basicRxReset32(millis());
    for(const char* c="LIST\r10 PRINT 42\r>";*c;++c)basicObserve32(*c);
    assert(basicPrompt32&&!basicBad32);basicTransferTick(millis());assert(view==TAPE&&captureReady47&&transitionS1951);
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(view==DEBUG&&!basicActive()&&!transitionS1951&&mex_peek(0x1400)==0x70);
    bool found=false;for(const auto& f:SafeSD::tapeFiles46)if(f.second.find("10 PRINT 42")!=std::string::npos)found=true;assert(found);
    puts("PASS RC51 synthetic LIST through parser and verified K7 commit resumes staged S19 load");
    activate(ASM);assert(importFree("ORG $1400\nMOVEQ #9,D0\nBRA.S *\n","PERSONAL.ASM"));const std::string draft=freeEditor->draft.text;
    learnHome47();openWork47(0,0);assert(post("work48:prepare:00")==200&&transitionPending50);assert(resolve("cancel",transitionToken51)==200&&basicActive());
    assert(post("work48:prepare:00")==200);assert(resolve("discard",transitionToken51)==200&&workIntact47()&&draft==freeEditor->draft.text);
    assert(workStep47());mex_run(100);assert(mex_reg(MEX_D0)==3);
    puts("PASS RC51 workshop protected transition uses real exercise and retains personal ASM draft");
    activate(DEBUG);assert(checkpointSave17());assert(mex_poke(0x1400,0x66));assert(checkpointRequest51());assert(resolve("cancel",transitionToken51)==200&&mex_peek(0x1400)==0x66);
    assert(checkpointRequest51());assert(resolve("discard",transitionToken51)==200&&mex_peek(0x1400)==0x5a&&basicActive());
    puts("PASS RC51 compatible BASIC checkpoint: cancel and explicit restore actual RAM");
    assert(mex_poke(0x1400,0x33));assert(post("replay-confirmed")==202&&transition50==Transition50::Replay);assert(resolve("cancel",transitionToken51)==200&&mex_peek(0x1400)==0x33);
    assert(post("replay-confirmed")==202);assert(resolve("discard",transitionToken51)==200&&mex_reg(MEX_PC)==0x900&&basicActive()&&!basicLoadedKnown32);
    puts("PASS RC51 replay guarded, actual entry snapshot restored and BASIC identity marked unverified");
    // K7 machine playback stages the verified object rather than overwriting BASIC RAM.
    activate(DEBUG);setView(TAPE);assert(tape46SelectCassette(3));assert(tape46SetRange(0x1400,0x1403,0x1400));
    assert(mex_poke(0x1400,0x70)&&mex_poke(0x1401,0x07)&&mex_poke(0x1402,0x60)&&mex_poke(0x1403,0xfe));
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(k46->rows==1);
    activate(TERM);setView(TAPE);assert(tape46SelectCassette(3));assert(k46->rows==1);
    assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(transitionPending50&&transitionS1951&&mex_peek(0x1400)==0x5a);
    assert(resolve("cancel",transitionToken51)==200&&!transitionS1951&&basicActive()&&mex_peek(0x1400)==0x5a);
    assert(tape46Refresh()&&tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(transitionPending50&&transitionS1951);
    assert(resolve("discard",transitionToken51)==200&&!basicActive()&&mex_peek(0x1400)==0x70);
    puts("PASS RC51 K7 machine playback stages validated object; cancel retains BASIC, discard loads code");
    resetTutor(true);assert(importFree("ORG $1400\nMOVEQ #1,D0\nBRA.S *\n","ONE.ASM"));assert(prepareAsm38(false));assert(checkpointSave17());
    assert(importFree("ORG $1500\nMOVEQ #2,D0\nBRA.S *\n","TWO.ASM"));assert(prepareAsm38(false));
    assert(!checkpointRestore17(true)&&mex_reg(MEX_PC)==0x1500);puts("PASS RC51 mismatched volatile checkpoint cannot mislabel another loaded program");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc50")){
    auto activate=[&](){powerOn=true;ready=true;entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");setView(BASIC);mex_pause();};
    auto capture=[&](Transition50 target){
        activate();terminal.reset();terminal.receive('>');assert(mex_resume());
        requestTransition50(target);tapTutorTransition47(400,220);assert(basicSending&&transitionPending50);
        // Synthetic LIST output; bypass the queue-drained condition explicitly.
        // Exercise the real parser and completion handler, not a historical BASIC ROM.
        for(const char* c="LIST\r10 PRINT 42\r>";*c;++c)basicObserve32(*c);
        assert(basicPrompt32&&!basicBad32&&captureBytes47);
        basicSending=false;basicPhase32=BasicPhase32::Idle;
        Basic8::Check check{};assert(Basic8::normalize(basicWire,basicNormalized34,&check));
        captureFinished47();assert(view==TAPE&&captureReady47&&transitionPending50&&mex_is_stopped());
    };
    auto record=[&](){assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();};
    activate();const auto pc=mex_reg(MEX_PC);const auto byte=mex_peek(0x1400);
    off();assert(powerOn&&editKind==EDIT_RETURN_TUTOR40&&transition50==Transition50::PowerOff);
    tapTutorTransition47(400,350);assert(powerOn&&basicActive()&&view==BASIC&&mex_reg(MEX_PC)==pc&&mex_peek(0x1400)==byte);
    restart50();assert(ESP.restarts==0&&transition50==Transition50::Restart);tapTutorTransition47(400,350);assert(ESP.restarts==0&&basicActive());
    puts("PASS RC50 POWER OFF and restart cancel preserve BASIC and CPU state");
    SafeSD::mounted=false;off();tapTutorTransition47(400,220);assert(powerOn&&basicActive()&&!transitionPending50&&view==BASIC);SafeSD::mounted=true;
    puts("PASS RC50 absent SD refuses save and cancels pending action");
    capture(Transition50::PowerOff);assert(tape46ToggleProtect461()&&tape46ToggleProtect461());assert(!tape46Record()&&powerOn&&basicActive());assert(tape46CommandKey(3)&&view==BASIC&&basicActive()&&!transitionPending50);
    puts("PASS RC50 protected cassette refuses REC; STOP cancels destination");
    // Clear queued synthetic LIST bytes by resetting and restoring fixture identity only.
    resetTutor(true);capture(Transition50::Restart);assert(tape46SelectCassette(2));SafeSD::failTapeCommit50=true;record();SafeSD::failTapeCommit50=false;
    assert(ESP.restarts==0&&view==BASIC&&basicActive()&&!transitionPending50);
    puts("PASS RC50 write failure cancels restart and retains BASIC");
    resetTutor(true);capture(Transition50::PowerOff);assert(tape46SelectCassette(2));record();assert(!powerOn&&!transitionPending50&&!SafeSD::tapeFiles46.empty());
    puts("PASS RC50 verified K7 commit resumes POWER OFF");
    powerOn=true;resetTutor(true);capture(Transition50::Restart);assert(tape46SelectCassette(2));record();assert(ESP.restarts==1&&!transitionPending50);
    puts("PASS RC50 verified K7 commit resumes ESP restart (stub)");
    resetTutor(true);activate();assert(importFree("ORG $1400\nMOVEQ #9,D0\nBRA.S *\n","PERSONAL.ASM"));setView(ASM);
    assert(freeBuild(false));requestTransition50(Transition50::AsmDebug);tapTutorTransition47(400,285);
    assert(view==DEBUG&&!basicActive()&&asm32.matches()&&mex_reg(MEX_PC)==0x1400&&mex_is_stopped());
    puts("PASS RC50 explicit ASM debug transition loads real MC68000 image");
    resetTutor(true);activate();assert(freeBuild(false));setView(ASM);beginWeb();
    uint32_t hash=2166136261u;for(const unsigned char* q=(const unsigned char*)freeEditor->draft.text;*q;++q)hash=(hash^*q)*16777619u;
    char req[80];snprintf(req,sizeof req,"DISCARD_PREPARE:%08lX:%08lX",(unsigned long)asm32.revision,(unsigned long)hash);
    web.args["plain"]=String(req);web.headers["X-MEX-File-Action"]="";web.call("/studio/native33",HTTP_POST);assert(web.code==409&&basicActive());
    web.headers["X-MEX-File-Action"]="confirmed";web.call("/studio/native33",HTTP_POST);assert(web.code==200&&!basicActive()&&view==DEBUG&&asm32.matches());
    puts("PASS RC50 Web native ASM requires explicit confirmation and matching revision/hash");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc48")){
    mex_pause();assert(importFree("ORG $1400\nMOVEQ #9,D0\nBRA.S *\n","PERSONAL.ASM"));
    const std::string draft=freeEditor->draft.text;beginWeb();
    auto post=[&](const char* command,bool confirmed=false){web.headers["X-MEX-File-Action"]=confirmed?"confirmed":"";web.args["plain"]=String(command);web.call("/studio/action",HTTP_POST);return web.code;};
    assert(post("nav:9")==200&&learnPage47==0);assert(post("work48:select:00")==200&&learnPage47==2);
    assert(post("work48:prepare:01",true)==409);assert(post("work48:prepare:00")==409);assert(post("work48:prepare:00",true)==200&&workIntact47());
    assert(post("work48:step:00")==200);mex_run(100);assert(mex_reg(MEX_D0)==3);
    assert(post("work48:step:00")==200);mex_run(100);assert(mex_reg(MEX_D0)==5);assert(post("work48:check:00")==200);
    assert(post("work48:replay:00")==409);assert(post("work48:replay:00",true)==200&&mex_reg(MEX_PC)==0x1400&&draft==freeEditor->draft.text);
    puts("PASS RC48 HTTP workshop real CPU, confirmation, STEP, goal, replay, draft retained");
    entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");setView(BASIC);
    assert(post("nav:1")==409&&view==BASIC&&basicActive());assert(post("basic48:terminal")==200&&view==TERM&&basicActive());assert(post("nav:1")==409&&basicActive());assert(post("reset")==202&&basicActive()&&transitionPending50);tapTutorTransition47(400,350);assert(basicActive()&&!transitionPending50&&view==TERM);
    assert(post("tutor48:discard")==409&&basicActive());
    // RC49 R1: exercise public actions and the shared guards with BASIC ownership.
    assert(mex_is_stopped());
    const auto savedPC=mex_reg(MEX_PC);const auto savedByte=mex_peek(0x1400);
    assert(freeBuild(false)); // Assembly/consultation is allowed.
    assert(!freeBuild(true,false)&&!prepareAsm38(false));
    assert(!replayEntry15()&&!checkpointRestore17(true));
    setView(DEBUG);assert(post("checkpoint19:import",true)==409);
    assert(post("entry-set:001400")==409&&post("poke:001400:FF")==409);
    assert(post("reg:000000:000000FF")==409);
    setView(MEM);assert(!memoryWrite(0x1400,1,0xff));
    web.args["plain"]=String("S1131400");web.call("/studio/load",HTTP_POST);assert(web.code==409);
    learnHome47();openWork47(0,0);assert(!workPrepare47(true));
    assert(basicActive()&&mex_reg(MEX_PC)==savedPC&&mex_peek(0x1400)==savedByte);
    setView(HOME);requestReset49();assert(editKind==EDIT_RETURN_TUTOR40);
    tapTutorTransition47(600,350);assert(editKind<0&&view==HOME&&basicActive());
    resetTutor();assert(basicActive()&&mex_reg(MEX_PC)==savedPC);
    puts("PASS RC49 R1 BASIC protection across ASM load, S19 HTTP, checkpoint, replay, memory/register, workshop and TFT RESET; assembly allowed");
    setView(TERM);

    // Synthetic prompt, real HTTP request and queue; no historical BASIC ROM in this test.
    terminal.reset();terminal.receive('>');assert(mex_resume());
    assert(post("tutor48:save")==409&&!basicSending&&basicActive());
    assert(post("tutor48:save",true)==200&&basicSending&&basicPhase32==BasicPhase32::Capture47);
    assert(post("nav:2")==409&&view==TERM&&basicActive());assert(post("reset")==409&&basicActive());
    assert(post("checkpoint19:export",true)==409&&post("port2-file19:cancel",true)==409);
    web.args["plain"]=String("REPLACE\nORG $1400\nNOP\n");web.call("/studio/source",HTTP_POST);assert(web.code==409);
    web.args["plain"]=String("S1131400");web.call("/studio/load",HTTP_POST);assert(web.code==409);
    assert(basicSending&&basicActive()&&view==TERM&&draft==freeEditor->draft.text);
    puts("PASS RC49 R1 concurrent HTTP checkpoint, port2, source and S19 requests refused during LIST");

    assert(post("term-abort")==200&&!basicSending&&basicActive()&&mex_is_stopped());
    puts("PASS RC48 HTTP LIST request, refusal of concurrent navigation/reset and cancellation without TUTOR reset (synthetic prompt)");
    assert(post("tutor48:discard",true)==200&&view==TERM&&!basicActive());
    puts("PASS RC48 HTTP BASIC transition refuses implicit reset and requires explicit confirmation");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc47")){
    mex_pause(); assert(importFree("ORG $1400\nMOVEQ #9,D0\nBRA.S *\n","PERSONAL.ASM"));
    const std::string draft=freeEditor->draft.text;
    learnHome47();tap(400,330);assert(learnPage47==1);tap(400,80);assert(learnPage47==2&&workIndex47==0);
    assert(workPrepare47(false)&&workConfirm47);assert(workPrepare47(true));assert(workIntact47()&&draft==freeEditor->draft.text);
    assert(workStep47());mex_run(100);assert(mex_is_stopped()&&mex_reg(MEX_D0)==3);
    assert(workStep47());mex_run(100);assert(mex_is_stopped()&&mex_reg(MEX_D0)==5);assert(workCheck47());
    assert(workReplay47()&&mex_reg(MEX_PC)==0x1400&&draft==freeEditor->draft.text);
    puts("PASS RC47 actual MC68000 workshop, two STEP, goal, replay and personal draft preservation");
    assert(basicDraft.assign("10 PRINT 99\n"));entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");mex_resume();setView(TERM);
    // Synthetic console response: exercise the exact LIST parser and K7 commit, not the historical ROM.
    captureTransition47=true;captureBytes47=captureLast47=0;basicWire[0]=0;basicSending=true;basicPhase32=BasicPhase32::Capture47;basicRxReset32(millis());
    for(const char* c="LIST\r10 PRINT 42\r>";*c;++c)basicObserve32(*c);
    assert(basicPrompt32&&!basicBad32);basicTransferTick(millis());assert(view==TAPE&&k46->capturedBasic47&&captureReady47&&mex_is_stopped());
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(view==TERM&&!basicActive()&&strstr(basicDraft.text,"99"));
    bool found=false;for(const auto& f:SafeSD::tapeFiles46)if(f.second.find("10 PRINT 42")!=std::string::npos)found=true;assert(found);
    puts("PASS RC47 synthetic LIST capture, different editor draft, K7 commit before TUTOR reset");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc46")){
    mex_pause();setView(TAPE);assert(tape46Refresh());assert(k46->catalogOK);const auto pc=mex_reg(MEX_PC);
    assert(basicDraft.assign("10 PRINT 42\n"));strcpy(basicName32,"DEMO.BAS");
    tap(178,272);tap(178,272);assert(tape46Busy());clockMs+=400;tape46Tick();assert(k46->transport.pos>0&&SafeSD::tapeFiles46.empty());
    tap(327,334);assert(k46->transport.motion==K46::Motion::Pause);clockMs+=500;tape46Tick();tap(272,334);assert(!tape46Busy()&&SafeSD::tapeFiles46.empty());
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(!tape46Busy()&&k46->rows==1&&SafeSD::tapeFiles46.size()==1);
    draw();saveFrame("/tmp/rc46_catalog.ppm");
    assert(k46->bankKnown&&k46->bankCounts[0][0]==1);const auto oldPos=k46->transport.pos;const auto oldGeneration=k46->generation;tape46Help();assert(k46->dialog==4);draw();saveFrame("/tmp/rc461_help.ppm");tap(178,272);assert(k46->dialog==4&&!tape46Busy()&&k46->helpKey==0);clockMs+=1801;tape46Tick();assert(k46->helpKey==1);tap(730,75);assert(k46->dialog==0&&k46->generation==oldGeneration&&k46->transport.pos==oldPos);
    tap(100,75);assert(k46->dialog==1);draw();saveFrame("/tmp/rc461_banks.ppm");tap(180,150);assert(k46->dialog==5&&k46->cassette==1&&k46->rows==1);draw();saveFrame("/tmp/rc461_preview.ppm");tap(560,145);assert(k46->dialog==5&&k46->face==2&&k46->rows==0);tap(180,145);assert(k46->face==1&&k46->rows==1);
    tap(600,400);tap(600,400);assert(k46->bankProtected[0]&&k46->dialog==5);tap(220,400);assert(!tape46Record());
    assert(tape46ToggleProtect461()&&tape46ToggleProtect461()&&!k46->bankProtected[0]);
    assert(k46->protectRevision[0]==2);setView(TERM);helpRC3();tap(500,385);assert(editKind==EDIT_TAPE_GUIDE461);const auto before=mex_reg(MEX_PC);tap(178,272);assert(mex_reg(MEX_PC)==before);tap(600,410);assert(editKind==EDIT_HELP);tap(150,385);assert(view==PROCESS42);setView(TAPE);assert(tape46Refresh());
    assert(tape46ChangeFace(2)&&k46->rows==0);assert(tape46ChangeFace(1)&&k46->rows==1);
    assert(basicDraft.assign("10 PRINT 99\n"));assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(view==BASIC&&strstr(basicDraft.text,"PRINT 42")&&mex_reg(MEX_PC)==pc);
    setView(TAPE);assert(tape46Refresh());assert(tape46SetRange(0x1400,0x1403,0x1400));k46->recType=2;assert(mex_poke(0x1400,0x70));assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(k46->rows==2);
    assert(mex_poke(0x1400,0));assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(view==DEBUG&&mex_peek(0x1400)==0x70&&mex_is_stopped());
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","COUNTER.ASM"));setView(ASM);openTape46(false,true);
    assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(view==ASM&&!asm32.modified());
    assert(importFree("ORG $1400\nMOVEQ #9,D0\nBRA.S *\n","OTHER.ASM"));openTape46(false,false);assert(k46->rows==2);
    assert(tape46SelectRow(1));clockMs+=30000;tape46Tick();assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(view==ASM&&!strcmp(freeEditor->draft.name,"COUNTER.ASM")&&strstr(freeEditor->draft.text,"#3"));
    setView(TAPE);assert(tape46Refresh());assert(tape46Rename("MON BASIC"));assert(!strcmp(k46->labels[0],"MON BASIC"));
    tap(44,329);assert(TapeAudio9::volume==0);tap(131,329);assert(TapeAudio9::volume==100);
    assert(tape46SelectRow(1));clockMs+=30000;tape46Tick();auto key=std::string("/MEX68K/tapes/")+k46->record[k46->selected].leaf;SafeSD::tapeFiles46[key].back()^=1;assert(tape46Play()&&!tape46Play()&&!tape46Busy());
    setView(TERM);menuActionRC45(NavRC45::Action::TutorSave46);assert(view==TAPE&&k46->tutorOrigin&&k46->dialog==3);assert(tape46SelectCassette(3));assert(tape46SetRange(0x1500,0x1503,0x1500));assert(tape46SetName461("TUTOR_DEMO"));assert(mex_poke(0x1500,0x4e));assert(tape46Record()&&tape46Record());clockMs+=30000;tape46Tick();assert(view==TERM);assert(mex_poke(0x1500,0));openTutorTape461(false);assert(view==TAPE&&k46->rows==1&&!strcmp(k46->record[0].title,"TUTOR_DEMO"));assert(tape46Play()&&tape46Play());clockMs+=30000;tape46Tick();assert(transitionPending50&&transitionMachine52&&mex_peek(0x1500)==0);tapTutorTransition47(400,285);assert(view==TERM&&mex_is_stopped()&&mex_peek(0x1500)==0x4e);
    puts("PASS RC46.1 cassette overview, face preview, append-only lock/unlock, context-preserving help, named TUTOR S19 save/load and safe return");
    puts("PASS RC46 virtual tape BASIC, ASM and machine code round trips, actual key hit/pause/abort, faces, labels, volume and corrupt CRC refusal");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc45")){
    using namespace SafeSD;
    tapeFixture45=true;
    for(unsigned i=1;i<=6;++i){char name[40];snprintf(name,sizeof name,"K45A%04u_PROGRAM.BAS",i);tapeFiles45[name]="10 PRINT 5\n";}
    tapeFiles45["K45B0001_OTHER.BAS"]="10 PRINT 7\n";
    tapeFiles45["DEMO.BAS"]="10 PRINT 9\n";
    tapeFiles45["K45A0008_PENDING.BAS.MEX27-PENDING"]="10 PRINT 3\n";
    mex_pause();setView(TAPE);const auto pc=mex_reg(MEX_PC);
    assert(tapeFaceSelect45(1));assert(tapePosition45[0]==1&&tapePosition45[3]==4&&tapeMore44&&tapeNext44==4);
    draw();saveFrame("/tmp/rc45_catalog.ppm");
    tapePage44=tapeNext44;assert(tapeScan135());assert(tapePosition45[0]==5&&tapePosition45[1]==6&&!tapeMore44);
    assert(tapePrevious45());assert(tapePosition45[0]==1&&tapePosition45[3]==4&&tapeMore44);
    assert(tapeFaceSelect45(2)&&tapePosition45[0]==1&&!tapeMore44);assert(tapeLoad9()&&view==BASIC&&strstr(basicDraft.text,"PRINT 7")&&mex_reg(MEX_PC)==pc);
    setView(TAPE);assert(tapeFaceSelect45(0)&&!strcmp(tapePath9,"/MEX68K/tapes/basic/DEMO.BAS"));
    assert(tapeFaceSelect45(1));assert(basicDraft.assign("10 PRINT 42\n"));strcpy(basicName32,"COUNTER.BAS");
    assert(tapeSave9()&&tapePosition45[tapeSlot9]==9&&tapeFiles45.count("K45A0009_COUNTER.BAS")&&tapeVerify16());
    assert(tapeFaceSelect45(1)&&tapePosition45[0]==1&&tapeMore44);
    tapePage44=tapeNext44;assert(tapeScan135());assert(tapePosition45[2]==9);tapeChoose37(2);assert(tapeLoad9()&&strstr(basicDraft.text,"PRINT 42")&&mex_reg(MEX_PC)==pc);
    setView(TAPE);assert(tapeFaceSelect45(2));assert(tapeSave9()&&tapeFiles45.count("K45B0002_COUNTER.BAS"));
    assert(tapeFaceSelect45(1));
    auto count=tapeFiles45.size();tapeReadError45=true;assert(!tapeFaceSelect45(2)&&tapeFace45==1);assert(!tapeSave9()&&tapeFiles45.size()==count);tapeReadError45=false;
    tapeFiles45["K45A0001_DUP.BAS"]="10 PRINT 0\n";assert(!tapeFaceSelect45(1)&&!tapeSave9());tapeFiles45.erase("K45A0001_DUP.BAS");
    assert(tapeOrdinal45("K45B9999_X.BAS",2)==9999&&tapeOrdinal45("A0001_OLD.BAS",1)==0);
    assert(atlasLookup45("  bne.s $1400")>=0&&!strcmp(atlas44[atlasLookup45("bne.s $1400")].mnemonic,"Bcc"));
    assert(!strcmp(atlas44[atlasLookup45("dbra D0,$1400")].mnemonic,"DBcc"));
    assert(!strcmp(atlas44[atlasLookup45("seq D0")].mnemonic,"Scc"));
    assert(atlasLookup45("dc.w $ffff")==-1&&atlasLookup45("--")==-1);
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","HELP.ASM"));
    assert(prepareAsm38(false)); setView(DEBUG);
    const auto helpPC=mex_reg(MEX_PC);auto helpReg=mex_reg(MEX_D0);
    std::string helpDraft=freeEditor->draft.text;
    assert(atlasCurrent45()&&view==KNOWLEDGE&&!strcmp(atlas44[atlasIndex44].mnemonic,"MOVEQ"));
    assert(mex_reg(MEX_PC)==helpPC&&mex_reg(MEX_D0)==helpReg&&helpDraft==freeEditor->draft.text);
    setView(HOME);draw();saveFrame("/tmp/rc451_home.ppm");tap(550,210);assert(view==TERM);setView(SETTINGS);draw();saveFrame("/tmp/rc451_settings.ppm");
    puts("PASS RC45.1 CRT touch opens TUTOR");
    puts("PASS RC45 PC mnemonic lookup: conditional families, read-only debugger help and unchanged draft/CPU");
    puts("PASS RC45 logical tape: sorted pages, face isolation, legacy archives, append after pending, re-open, duplicate/read-error refusal, RAM untouched");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc44")){
    setView(KNOWLEDGE);draw();tap(600,400);assert(atlasMode44&&atlasList44);draw();
    tap(100,75);assert(!atlasList44&&atlasIndex44==0);draw();saveFrame("/tmp/rc44_atlas.ppm");
    auto pc=mex_reg(MEX_PC);tap(400,400);assert(atlasConfirm44&&view==KNOWLEDGE);tap(400,400);
    assert(view==ASM&&strstr(freeEditor->draft.text,"ABCD D1,D0")&&mex_reg(MEX_PC)==pc);
    mex_pause();setView(TAPE);assert(tapeScan135());draw();saveFrame("/tmp/rc44_catalog.ppm");
    assert(tapeSummary135[0].readable&&!strcmp(tapePath9,"/MEX68K/tapes/basic/DEMO.BAS"));
    puts("PASS RC44 TFT atlas list/detail/confirm/source isolation and cassette catalog");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc43")){
    setView(HOME);draw();saveFrame("/tmp/rc43_home.ppm");
    tap(265,325);assert(mex_pending_irq()==7);tap(322,325);assert(mex_pending_irq()==0);
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","RC43.ASM"));
    assert(prepareAsm38(false));char context[256];context32(context,sizeof context);assert(strstr(context,"RC43.ASM"));
    setView(ASM);freeEditor->keyboard=true;draw();saveFrame("/tmp/rc43_keyboard.ppm");
    std::string original=freeEditor->draft.text;tap(40,245);std::string changed=freeEditor->draft.text;assert(changed!=original);tap(250,420);assert(original==freeEditor->draft.text);tap(345,420);assert(changed==freeEditor->draft.text);
    saveDialog1322(false);strcpy(studioInput,"RC43NEW.ASM");draw();saveFrame("/tmp/rc43_save.ppm");tap(600,200);assert(saveStage43==100&&SafeSD::savedData1322==changed);draw();saveFrame("/tmp/rc43_saved.ppm");
    setView(FILES);fileRoot(4);draw();saveFrame("/tmp/rc43_files.ppm");assert(NavRC45::list(NavRC45::files).count==3);
    menu=1;slide=320;slideSide=1;draw();saveFrame("/tmp/rc43_menu.ppm");menu=slide=0;
    setView(SETTINGS);settingsFamily462=0;for(unsigned i=0;i<6;++i){tap(100,89+i*56);assert(settingsFamily462==i+1);draw();tap(100,423);assert(settingsFamily462==0);}tap(100,155);assert(settingsFamily462==2);tap(250,280);assert(TapeAudio9::volume==0);tap(785,280);assert(TapeAudio9::volume==100);tap(100,423);draw();saveFrame("/tmp/rc462_settings.ppm");puts("PASS RC46.2 six settings categories, return and actual tape volume control");
    setView(TERM);tap(700,465);assert(!restartArmed43&&ESP.restarts==0);setView(SETTINGS);settingsFamily462=0;tap(700,465);assert(!restartArmed43);tap(100,388);assert(settingsFamily462==6);tap(700,465);assert(restartArmed43&&ESP.restarts==0);draw();saveFrame("/tmp/rc43_restart.ppm");tap(220,300);assert(!restartArmed43&&ESP.restarts==0);tap(700,465);tap(550,300);assert(ESP.restarts==0&&transitionMachine52&&transitionPending50);tapTutorTransition47(400,285);assert(ESP.restarts==1);
    puts("PASS RC43 historical IRQ7/reset, source context, editor undo/redo, verified save, simplified files, restart confirmation");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc42")){
    strcpy(programName,"TUTOR 1.3");
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nFIN: BRA.S FIN\n","DEMO.ASM"));
    assert(Assembly42::tutor(freeEditor->draft.text).line==1);
    assert(Assembly42::tutor("MOVEQ #3,D0\nFIN: BRA.S FIN").line==2);
    assert(Assembly42::tutor("DC.W $7003\nMOVEQ #3,D0").line==0);
    assert(Assembly42::tutor("GO 1400").line==1);
    const unsigned before=mex_pending_input();const unsigned pc=mex_reg(MEX_PC);
    setView(HOME);draw();saveFrame("/tmp/rc42_home.ppm");menuActionRC45(NavRC45::A::Process42);assert(view==PROCESS42);draw();saveFrame("/tmp/rc42_process.ppm");
    tap(300,75);assert(processTab42==1);draw();saveFrame("/tmp/rc42_architecture.ppm");
    tap(500,75);assert(processTab42==2);draw();saveFrame("/tmp/rc42_guide.ppm");
    assert(!prepareTutorLine42());assert(mex_pending_input()==before&&mex_reg(MEX_PC)==pc);
    tap(175,325);tap(400,325);assert(view==TERM&&!strcmp(input," MOVEQ #3,D0"));assert(mex_pending_input()==before&&mex_reg(MEX_PC)==pc);
    setView(PROCESS42);assert(!prepareTutorLine42());assert(!strcmp(input," MOVEQ #3,D0"));
    inputLen=0;input[0]=0;assert(openTutorAsm42());assert(!strcmp(input,"MM 1400;DI"));assert(mex_pending_input()==before);
    strcpy(programName,"OTHER.ASM");assert(!openTutorAsm42());
    assert(asmProfile42==1&&!freeBuild(false));
    assert(profileForPath42("/MEX68K/asm/tutor/test.asm")==1&&profileForPath42("/MEX68K/asm/resident/test.asm")==2&&profileForPath42("/MEX68K/asm/test.asm")==0);
    setView(PROCESS42);processTab42=0;tap(700,135);tap(600,420);assert(view==PROCESS42&&processChoice42==2);
    tap(390,135);tap(600,420);assert(view==ASM&&asmProfile42==0);assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","MODERN.ASM"));
    assert(prepareAsm38(false)&&view==DEBUG&&mex_reg(MEX_PC)==0x1400);
    setView(PROCESS42);tap(700,75);assert(processTab42==3);draw();saveFrame("/tmp/rc42_formats.ppm");tap(600,420);assert(view==FILES&&!strcmp(fileFolder,"/MEX68K/s19"));
    puts("PASS RC42 navigation, source structure, leading space, no automatic transmission, input preservation, unavailable resident, native assembly");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc39")){
    assert(wifiAllowed39(true,0)&&!wifiAllowed39(true,4)&&!wifiAllowed39(false,0));
    mex_pause();setView(ASM);
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","TEST.ASM"));
    assert(prepareAsm38(false));assert(view==DEBUG&&mex_is_stopped());
    debugPage9=3;draw();saveFrame("/tmp/rc39_debug.ppm");
    tap(320,130);assert(debugPage9==0);tap(270,135);assert(debugPage9==1);tap(700,135);assert(debugPage9==3);
    tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(600,350);assert(editKind<0&&!transitionPending50);
    tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(400,285);assert(editKind<0&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1400);
    notice("obsolete");setView(FILES);assert(message[0]==0);fileFilter16=2;fileRoot(0);assert(fileFilter16==0);
    openEditorFiles38(true,false);assert(fileFilter16==2);setView(BASIC);setView(FILES);assert(fileFilter16==0);
    puts("PASS RC39 panic recovery policy, debugger tabs, explicit replay, contextual messages, file filters");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc41")){
    mex_pause();setView(ASM);
    assert(!mex_entry_available());
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nADDQ.L #2,D0\nMOVE.B D0,$1800.L\nBRA.S *\n","REPLAY.ASM"));
    assert(prepareAsm38(false));assert(view==DEBUG&&mex_is_stopped()&&mex_entry_available());
    const unsigned original=mex_reg(MEX_D0), originalMem=mex_peek(0x1800);
    debugPage9=3;draw();saveFrame("/tmp/rc41_summary_initial.ppm");
    tap(700,95);mex_run(100);assert(mex_is_stopped()&&mex_reg(MEX_D0)==3&&debugCompare&&priorRegs[MEX_D0]==original);
    tap(700,95);mex_run(100);assert(mex_is_stopped()&&mex_reg(MEX_D0)==5&&priorRegs[MEX_D0]==3);
    draw();saveFrame("/tmp/rc41_summary_delta.ppm");
    tap(700,95);mex_run(100);assert(mex_peek(0x1800)==5);
    assert(mex_poke(0x1400,0));forgetRam32();assert(!loadedMapValid);
    tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(400,285);
    assert(mex_is_stopped()&&mex_reg(MEX_PC)==0x1400&&mex_reg(MEX_D0)==original&&mex_peek(0x1800)==originalMem&&!debugCompare&&loadedMapValid&&asm32.matches()&&freeAddressLine(0x1400));
    tap(100,95);mex_run(100);assert(!mex_is_stopped()&&mex_reg(MEX_D0)==5);
    tap(300,95);assert(mex_is_stopped()&&debugCompare&&priorRegs[MEX_D0]==original);
    tap(100,95);mex_run(100);tap(500,135);tap(560,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(400,285);assert(mex_is_stopped()&&mex_reg(MEX_PC)==0x1400);
    debugPage9=3;
    // Academy uses the same source loader, preparation and entry snapshot.
    setView(LEARN);assert(studioOpenExample(0));assert(prepareAsm38(false));assert(mex_reg(MEX_PC)==0x1400);
    tap(700,95);mex_run(100);assert(mex_reg(MEX_D0)==3);setView(LEARN);setView(DEBUG);
    debugPage9=3;tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(400,285);assert(mex_is_stopped()&&mex_reg(MEX_PC)==0x1400);
    resetTutor();setView(DEBUG);tap(250,460);assert(editKind<0&&!mex_entry_available());
    puts("PASS RC41 native STEP deltas, RUN/STOP deltas, restart CPU/RAM while stopped or running, Academy source path, unavailable entry");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc40")){
    assert(wifiAllowed39(true,0)&&!wifiAllowed39(true,4)&&!wifiAllowed39(false,0));
    mex_pause();setView(ASM);
    assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","TEST.ASM"));
    assert(prepareAsm38(false));assert(view==DEBUG&&mex_is_stopped());
    debugPage9=3;draw();saveFrame("/tmp/rc40_summary.ppm");
    tap(100,135);assert(debugPage9==0);draw();saveFrame("/tmp/rc40_regs.ppm");
    tap(300,135);assert(debugPage9==1);draw();saveFrame("/tmp/rc40_code.ppm");
    tap(500,135);assert(debugPage9==2);draw();saveFrame("/tmp/rc40_mem.ppm");
    tap(700,135);assert(debugPage9==3);
    tap(700,95);mex_run(100);assert(mex_is_stopped()&&mex_reg(MEX_D0)==3);
    for(int i=0;i<4;i++){tap(100+195*i,135);assert(debugPage9==unsigned(i));}
    menu=2;slide=320;slideSide=2;draw();saveFrame("/tmp/rc40_navigation.ppm");menu=slide=0;
    tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(600,350);assert(editKind<0&&!transitionPending50);
    tap(250,460);assert(editKind==EDIT_RETURN_TUTOR40&&transitionMachine52&&transition50==Transition50::Replay);tap(400,285);assert(editKind<0&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1400);
    notice("obsolete");setView(FILES);assert(message[0]==0);fileFilter16=2;fileRoot(0);assert(fileFilter16==0);
    openEditorFiles38(true,false);assert(fileFilter16==2);setView(BASIC);setView(FILES);assert(fileFilter16==0);
    puts("PASS RC40 debugger four separate views, fixed STEP, explicit replay, contextual messages and file filters");
    mex_pause();entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");setView(TERM);
    assert(basicActive());unsigned count=mex_pending_input();assert(!interruptBasic40()&&mex_pending_input()==count);
    mex_resume();tap(400,75);assert(mex_pending_input()==count+1);draw();saveFrame("/tmp/rc40_term.ppm");
    menuActionRC45(NavRC45::A::ReturnTutor39);assert(editKind==EDIT_RETURN_TUTOR40);tap(600,350);assert(editKind<0&&basicActive());
    puts("PASS RC40 BASIC interrupt enqueues one byte, paused CPU refuses, Return TUTOR cancel preserves context (synthetic)");
    return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--rc38")){
    mex_pause();setView(ASM);
    menuActionRC45(NavRC45::A::OpenSd46);assert(view==FILES&&editorPicker38==1&&!strcmp(fileFolder,"/MEX68K/asm"));
    fileParent();assert(!strcmp(fileFolder,"/MEX68K/asm"));
    draw();saveFrame("/tmp/rc38_picker.ppm");
    tap(100,189);tap(600,420);assert(view==ASM&&!asm32.modified()&&editKind<0);
    assert(!strcmp(freeEditor->draft.name,"Test.asm"));
    draw();saveFrame("/tmp/rc38_asm.ppm");
    tap(650,420);assert(view==DEBUG&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1400&&asm32.matches());
    assert(mex_step(0));mex_run(100);assert(mex_reg(MEX_D0)==3);
    auto pc=mex_reg(MEX_PC);setView(ASM);tap(650,420);assert(view==DEBUG&&mex_reg(MEX_PC)==pc);
    setView(ASM);menuActionRC45(NavRC45::A::OpenSd46);tap(100,189);tap(600,420);assert(view==ASM&&asm32.matches());
    puts("PASS RC38 filtered picker, clean open, one-click debug, STEP, return to PC and reopen identical loaded source");
    assert(importFree("ORG $1400\nMOVEQ #7,D0\nBRA.S *\n","CHANGE.ASM"));
    menuActionRC45(NavRC45::A::OpenSd46);tap(100,189);tap(600,420);assert(editKind==EDIT_REPLACE);
    draw();saveFrame("/tmp/rc38_unsaved.ppm");
    tap(650,220);assert(editKind<0&&view==FILES&&asm32.modified());
    tap(600,420);assert(editKind==EDIT_REPLACE);tap(100,220);assert(view==ASM&&studioModal==18&&pendingOpen38);
    strcpy(studioInput,"CHANGE.ASM");tap(600,200);assert(!studioModal&&!pendingOpen38&&!strcmp(SafeSD::savedPath1322.c_str(),"/MEX68K/asm/CHANGE.ASM"));
    assert(!strcmp(freeEditor->draft.name,"Test.asm")&&!asm32.modified());
    assert(importFree("ORG $1400\nNOTANINSTRUCTION\n","BAD.ASM"));
    const auto oldPC=mex_reg(MEX_PC);const auto oldD0=mex_reg(MEX_D0);assert(!prepareAsm38(true)&&mex_reg(MEX_PC)==oldPC&&mex_reg(MEX_D0)==oldD0);
    assert(importFree("ORG $1600\nMOVEQ #9,D0\nBRA.S *\n","RUN.ASM"));
    // RC53: the first touch stages a three-choice transition; only discard authorizes replacement.
    tap(390,420);assert(view==ASM&&transitionPending50&&transitionMachine52&&mex_is_stopped()&&mex_reg(MEX_PC)==oldPC&&mex_reg(MEX_D0)==oldD0);
    tapTutorTransition47(400,285);assert(view==DEBUG&&!mex_is_stopped()&&mex_reg(MEX_PC)==0x1600);mex_run(100);assert(mex_reg(MEX_D0)==9);
    startStep(false);for(int i=0;i<4&&!mex_is_stopped();++i)mex_run(100);assert(mex_is_stopped());
    puts("PASS RC38 dirty confirmation, save and open, native build error preserves RAM, explicit replacement confirmation, automatic STOP/STEP");
    setView(BASIC);menuActionRC45(NavRC45::A::OpenSd46);assert(view==FILES&&editorPicker38==2&&!strcmp(fileFolder,"/MEX68K/basic"));
    tap(100,145);tap(600,420);assert(view==BASIC&&basicSavedKnown30&&strstr(basicDraft.text,"PRINT 5"));
    draw();saveFrame("/tmp/rc38_basic.ppm");
    const auto before=mex_reg(MEX_PC);tap(390,420);assert(basicPanel30==10);tap(400,270);assert(transitionPending50&&transitionMachine52);tapTutorTransition47(400,285);assert(!basicWaitTutor38&&!basicSending&&mex_reg(MEX_PC)==before);
    assert(basicDraft.assign("10 PRINT 5\n"));
    entryKnown=true;entryPC=0x900;strcpy(programName,"Tiny BASIC 1.2");mex_resume();setView(TERM);
    strcpy(basicWire,"10 PRINT 5\n");basicTransferRevision32=basicDraft.revision;basicSending=true;basicAutoRun38=true;basicPhase32=BasicPhase32::List;
    basicList32.begin(basicWire);basicList32.line("10 PRINT 5",basicWire);basicPrompt32=true;basicBad32=false;basicDeadline32=millis()+10000;basicTotalDeadline32=millis()+10000;
    terminal.reset();terminal.receive('>');basicTransferTick(millis());assert(!basicSending&&basicLoadedKnown32&&!basicAutoRun38&&view==TERM&&mex_pending_input()==4);
    puts("PASS RC38 BASIC picker, missing-ROM preflight preserves previous program, verified synthetic LIST queues RUN");
    return 0;
 }
 if(argc>1&&(!strcmp(argv[1],"--rc36")||!strcmp(argv[1],"--rc37"))){
    mex_pause();setView(ASM);assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","NEW.ASM"));
    static StudioDraft42::Free rec36;studioRecord=&rec36;assert(studioStore.begin());
    assert(!studioSaveSlot(0,"NEW.ASM"));assert(!basicSave());
    studioPersistTick(true);size_t n=0;assert(!studioStore.load(0,&rec36,sizeof rec36,n));
    saveDialog1322(false);assert(studioModal==18&&!strcmp(saveFolder32,"/MEX68K/asm"));
    tap(700,420);assert(studioModal==28&&saveCount36==1&&!strcmp(saveRows36[0].name,"Nested"));
    tap(50,165);assert(!strcmp(saveFolder32,"/MEX68K/asm/Nested"));
    tap(50,400);assert(!strcmp(saveFolder32,"/MEX68K/asm"));
    tap(50,400);assert(!strcmp(saveFolder32,"/MEX68K/asm"));
    tap(500,400);assert(studioModal==18);strcpy(studioInput,"NEW.ASM");tap(600,200);
    assert(!studioModal&&SafeSD::savedPath1322=="/MEX68K/asm/NEW.ASM");
    setView(ASM);tap(540,100);assert(view==FILES&&!strcmp(fileFolder,"/MEX68K/examples/asm"));
    fileRoot(4);fileParent();assert(!strcmp(fileFolder,"/MEX68K"));
    setView(BASIC);assert(basicDraft.assign("10 PRINT 5\n"));saveDialog1322(true);assert(!strcmp(saveFolder32,"/MEX68K/basic"));
    tap(700,420);assert(studioModal==28);tap(50,400);assert(!strcmp(saveFolder32,"/MEX68K/basic"));tap(500,400);strcpy(studioInput,"NEW.BAS");tap(600,200);assert(!studioModal&&SafeSD::savedPath1322=="/MEX68K/basic/NEW.BAS");
    menuActionRC45(NavRC45::Action::Extensions36);assert(view==EXTENSIONS36);draw();saveFrame("/tmp/rc37_extensions.ppm");
    tap(100,330);assert(view==BOARD36);tap(500,80);assert(boardDetail37==0);tap(500,280);assert(boardDetail37==5);draw();saveFrame("/tmp/rc37_board.ppm");puts("PASS RC37 board legend touch selection J1 and RESET");
    tap(100,410);assert(view==EXTENSIONS36);tap(100,150);assert(view==TAPE);
    assert(tapeScan135());assert(tapeSummary135[0].readable);assert(!strcmp(tapePath9,"/MEX68K/tapes/basic/DEMO.BAS"));
    assert(tapeLoad9());assert(view==BASIC&&strstr(basicDraft.text,"PRINT 5"));
    setView(TAPE);assert(tapeVerify16());assert(basicDraft.assign("10 PRINT 123\n"));assert(!tapeVerify16());
    assert(tapeSave9());assert(tapeSourcePath37(tapePath9));assert(tapeVerify16());
    tapeChoose37(1);assert(!tapePath9[0]&&!tapeLoad9()&&!tapeVerify16());
    puts("PASS RC37 SD tape scan, select, load, verify, save, empty selection refusal");
    puts("PASS RC36 actual host UI: no Flash program writes; SD folder picker ASM/BASIC and root boundary; save paths; examples folder; Extensions and board navigation");return 0;
 }
 // RC21: HOME displays actual retained terminal output, with no static text or SD access.
 if(argc<=2){
 terminal.reset(); setView(HOME); draw();
 uint16_t blankCrt[HomeCrt21::W*HomeCrt21::H];
 for(int y=0;y<HomeCrt21::H;++y)memcpy(blankCrt+y*HomeCrt21::W,frame+(HomeCrt21::Y+y)*800+HomeCrt21::X,HomeCrt21::W*2);
 const char* sample="HOST TEST ACIA1\r\n0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmn";
 for(const char* q=sample;*q;++q)terminal.receive(uint8_t(*q));
 HomeCrt21::Visible<HomeCrt21::Columns,HomeCrt21::Rows> recent; recent.capture(terminal);
 assert(recent.size()==3&&strcmp(recent.line(0),"HOST TEST ACIA1")==0&&strlen(recent.line(1))==HomeCrt21::Columns);
 draw(); unsigned changedCrt=0;
 for(int y=0;y<HomeCrt21::H;++y)for(int x=0;x<HomeCrt21::W;++x){
    if(blankCrt[y*HomeCrt21::W+x]!=frame[(HomeCrt21::Y+y)*800+HomeCrt21::X+x]){
        assert(x>=HomeCrt21::TextX&&x<HomeCrt21::TextX+HomeCrt21::Columns*HomeCrt21::CellW);
        assert(y>=HomeCrt21::TextY&&y<HomeCrt21::TextY+HomeCrt21::Rows*HomeCrt21::CellH); ++changedCrt;
    }
 }
 assert(changedCrt>0); if(!prefix.empty())saveFrame(prefix+"/rc23_home.ppm");
 assert(frame[50*800+408]==0&&frame[50*800+751]==0&&frame[65*800+16]==0&&frame[55*800+390]==0);
 puts("PASS RC23 equipment stage: black corners and gap; dynamic terminal retained");
 tap(580,190);assert(view==TERM); terminal.reset();
 }
 assert(!strcmp(StudioButtons::hit(true,false,725,95,true)->op,"step"));
 assert(!strcmp(StudioButtons::hit(true,false,440,95,false)->op,"step"));
 for(const char* hex="0123456789ABCDEF";*hex;++hex){
    char digits[9];memset(digits,*hex,8);digits[8]=0;
    assert(gfx::largeur_texte(digits,POLICE_18)<=104);
 }
 for(unsigned i=0;i<16;++i){
    auto box=StudioRC3::reg(i);char name[8];
    assert(box.x>=StudioRC3::SummaryCodeRight && box.x+box.w<=800);
    assert(3+gfx::largeur_texte(regName(i,name),POLICE_13)+3+104+4<=box.w);
    assert(StudioRC3::hitReg(box.x+box.w/2,box.y+box.h/2)==int(i));
 }
 puts("PASS RC21 HOME live terminal render, wrap, isolated glyphs and full terminal access; summary STEP right only and full 8-digit register fit");
 debugPage9=3;setView(ASM);assert(freeMode&&freeEditor);assert(importFree("ORG $1400\nMOVEQ #3,D0\nADDQ.L #2,D0\nBRA.W *\n","counter.asm"));
 tap(68,140);assert(freeEditor->keyboard&&freeEditor->draft.cursor==0);
 tap(14+4*78+5,230);assert(freeEditor->draft.text[0]=='5');
 tap(700,100);assert(editorMenu34);tap(300,235);
 assert(!strcmp(freeEditor->draft.text,"ORG $1400\nMOVEQ #3,D0\nADDQ.L #2,D0\nBRA.W *\n"));
 tap(730,420);assert(!freeEditor->keyboard);tap(700,100);tap(300,288);assert(freeEditor->zoom==3);
 unsigned pcBefore=mex_reg(MEX_PC);tap(100,420);assert(freeResult.bytes==8&&mex_reg(MEX_PC)==pcBefore);if(!prefix.empty()){draw();saveFrame(prefix+"/asm.ppm");}tap(300,420);if(transitionPending50){assert(transition50==Transition50::AsmLoad);tap(400,285);}else if(!entryKnown&&!mex_is_stopped()){assert(view==ASM&&mex_reg(MEX_PC)==pcBefore);tap(300,420);}assert(view==ASM&&entryKnown&&mex_is_stopped());setView(DEBUG);assert(view==DEBUG&&entryKnown&&mex_reg(MEX_PC)==0x1400&&mex_is_stopped());draw();tap(725,95);assert(mex_run(1200)>=0&&mex_is_stopped()&&mex_reg(MEX_D0)==3);draw();assert(debugCompare);if(!prefix.empty())saveFrame(prefix+"/debug.ppm");
 tap(100,135);assert(debugPage9==0);auto c=reg9(0);tap(c.x+5,c.y+5);assert(editKind==EDIT_REG);enterHex("12345678");assert(mex_reg(MEX_D0)==0x12345678&&editKind<0);auto old=mex_reg(MEX_SR);tap(14+2*87+5,365);assert(mex_reg(MEX_SR)==(old^4));
 tap(500,135);assert(debugPage9==2);mem=0x1500;tap(125,205);assert(editKind==EDIT_BYTE);enterHex("AB");assert(mex_peek(0x1500)==0xab);mem=0x8000;tap(125,205);assert(editKind<0);mem=0x1500;
 tap(300,135);assert(debugPage9==1);draw();tap(30,210);clockMs+=100;tap(30,210);assert(mex_has_breakpoint(mex_reg(MEX_PC)));tap(400,460);assert(mex_reg(MEX_PC)==0x1400&&mex_peek(0x1500)==0xab);tap(560,460);assert(transitionPending50&&transition50==Transition50::Replay);tap(400,350);assert(!transitionPending50&&mex_peek(0x1500)==0xab);tap(560,460);assert(transitionPending50);tap(400,285);assert(!transitionPending50&&mex_peek(0x1500)!=0xab);puts("PASS TFT: real register/CCR/RAM edit, ROM refused, breakpoint, entry PC and confirmed replay");
 setView(ASM);tap(540,100);assert(view==FILES&&!strcmp(fileFolder,"/MEX68K/examples/asm"));assert(entryCount>0);selected=0;assert(openSelected(true));assert(view==ASM&&strstr(freeEditor->draft.text,"MOVEQ"));tap(100,420);assert(freeResult.bytes>0);tap(300,420);if(transitionPending50){assert(transition50==Transition50::AsmLoad);tap(400,285);}tap(700,420);assert(view==DEBUG&&entryPC==0x1400);assert(mex_step(0));mex_run(100);assert(mex_reg(MEX_D0)==3);assert(freePCLine()==3&&!strcmp(freeEditor->draft.text,studioExamples42[0].source));setView(ASM);puts("PASS RC4.2 TFT: direct editor, keyboard, undo, zoom, source example, native assemble/load and STEP mapping");
 // RC55 migration: preserve the old modal coverage, with current SD-only writes.
 static StudioDraft42::Free rec;studioRecord=&rec;assert(studioStore.begin());setView(ASM);
 const auto modalPC=mex_reg(MEX_PC);const auto modalFlash=resources.flash.count;
 // A saved source can be replaced without a redundant warning.
 assert(!asm32.modified());tap(40,100);assert(studioModal==1);tap(550,200);
 assert(studioModal==0&&freeEditor->keyboard&&!strcmp(freeEditor->draft.text,"    ORG $1400\n"));
 assert(importFree("MOVEQ #3,D0\nNOP\n","saved.asm"));
 tap(40,100);assert(studioModal==1);tap(550,200);assert(studioConfirm&&!strcmp(freeEditor->draft.name,"saved.asm"));tap(720,100);assert(!studioModal&&!strcmp(freeEditor->draft.name,"saved.asm"));
 studioDialog(20);draw();if(!prefix.empty())saveFrame(prefix+"/save19.ppm");tap(60,150);assert(studioModal==18);tap(720,100);assert(!studioModal);
 saveDialog1322(false);strcpy(studioInput,"SAVED55.ASM");tap(600,200);assert(!studioModal&&!asm32.modified()&&SafeSD::savedData1322=="MOVEQ #3,D0\nNOP\n");
 assert(!studioSaveSlot(0,"saved.asm")&&resources.flash.count==modalFlash);
 // Seed a pre-existing legacy file using the fixture, never through firmware write APIs.
 StudioDraft42::pack(rec,*freeEditor);strcpy(rec.name,"saved.asm");assert(studioStore.save(1,&rec,sizeof rec));studioScan();
 assert(importFree("NOP\n","changed.asm"));studioLibrary(false);assert(studioModal==4);tap(60,150);assert(studioConfirm);tap(60,150);assert(!studioModal&&!strcmp(freeEditor->draft.text,"MOVEQ #3,D0\nNOP\n"));
 assert(mex_reg(MEX_PC)==modalPC&&resources.flash.count==modalFlash);
 puts("PASS RC55 actual TFT modals: clean/dirty new, cancel, verified SD save, legacy read-only open and RAM unchanged");
 tap(760,20);slide=320;slideSide=menu;draw();if(!prefix.empty())saveFrame(prefix+"/menu.ppm");tap(550,85);assert(view==HOME);puts("PASS TFT: RC45 editor navigation, separate assemble/load, real STEP, menu navigation");
 setView(ASM);assert(importFree("ORG $2400\nMOVEQ #3,D0\nBRA.S *\n","origin.asm"));assert(freeBuild(false));mex_pause();assert(freeBuild(true));assert(mem==0x2400&&view==DEBUG);menu=0;slide=320;draw();assert(!Display::lastDedup);slide=0;draw();assert(Display::lastDedup);menu=1;slide=48;draw();assert(!Display::lastDedup);menu=slide=0;draw();assert(Display::lastDedup);assert(resources.transitions>0&&resources.sent>0&&resources.flash.count==modalFlash);puts("PASS RC4.3 TFT integration: native origin follows dump, stable/animated dedup policy, transition/frame/flash counters");
 // RC5 geometry + real UI handlers for new tools, not simulated display transfers.
 assert(mex_trace_capacity()==128);assert(view==DEBUG);tap(725,95);assert(mex_run(1000)>=0&&mex_is_stopped());draw();assert(debugCompare);
 tap(700,135);tap(400,460);assert(editKind==EDIT_TRACE&&mex_trace_count()>0);draw();if(!prefix.empty())saveFrame(prefix+"/trace.ppm");tap(690,100);assert(editKind<0);
 menuActionRC45(NavRC45::Action::Watch);assert(editKind==EDIT_WATCH);tap(100,200);assert(editKind==EDIT_WATCH_ADDR);enterHex("2800");assert(editKind==EDIT_WATCH&&mex_watchpoint_slot_address(0)==0x2800&&mex_watchpoint_slot_mode(0)==2);tap(460,200);assert(mex_watchpoint_slot_mode(0)==3);tap(590,200);assert(mex_watchpoint_width27(0)==2);tap(590,200);assert(mex_watchpoint_width27(0)==4);draw();if(!prefix.empty())saveFrame(prefix+"/rc27_watch.ppm");tap(660,200);assert(mex_watchpoint_slot_mode(0)==0);tap(100,150);assert(editKind==EDIT_BP_LIST);tap(100,150);assert(editKind==EDIT_BP_ADDR);enterHex("2400");assert(editKind==EDIT_BP_LIST&&mex_has_breakpoint(0x2400));tap(690,100);assert(editKind<0);
 menuActionRC45(NavRC45::Action::Stack);assert(editKind==EDIT_STACK);draw();if(!prefix.empty())saveFrame(prefix+"/stack.ppm");tap(450,150);assert(editKind==EDIT_REG&&editTarget==MEX_SSP);enterHex("00007FF0");assert(mex_reg(MEX_SSP)==0x7ff0);
 tap(100,135);tap(230,460);assert(editKind==EDIT_FLAGS);unsigned sro=mex_reg(MEX_SR);tap(260,350);assert((mex_reg(MEX_SR)&0x700)==(((sro>>8)+1)&7)*256);tap(600,350);assert(editKind==EDIT_IRQ);draw();if(!prefix.empty())saveFrame(prefix+"/irq.ppm");tap(690,100);assert(editKind<0);
 tap(700,135);tap(550,460);assert(editKind==EDIT_ENTRY);enterHex("2400");assert(entryPC==0x2400&&mex_reg(MEX_PC)==0x2400);tap(300,135);draw();scrollDis(1);assert(!disFollow&&disAddress==0x2402);tap(100,170);assert(disFollow);tap(380,170);assert(view==ASM);
 puts("PASS RC5 TFT: trace, watch edit/mode/off, BP list, SSP edit, IPL, IRQ view, set entry, disassembly scroll and mapped source navigation");
 // RC55 migration of RC5.x lifecycle: automatic user-program Flash writes are prohibited.
 assert(view==ASM);menu=slide=studioModal=0;editKind=-1;pressed=false;
 assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","deferred.asm"));
 assert(freeBuild(false));mex_pause();assert(freeBuild(true));mex_resume();
 const auto writes=resources.flash.count;const auto savedBefore=studioSaved;
 for(int i=0;i<5;i++){clockMs+=3000;mexP4Loop();}
 assert(view==DEBUG&&resources.flash.count==writes&&studioSaved==savedBefore);
 assert(!studioSaveSlot(1,"blocked.asm"));mex_pause();clockMs+=6000;mexP4Loop();assert(resources.flash.count==writes);
 setView(ASM);mex_resume();clockMs+=6000;mexP4Loop();assert(resources.flash.count==writes);
 mex_pause();setView(HOME);clockMs+=16000;mexP4Loop();assert(resources.flash.count==writes);
 size_t stored=0;assert(!studioStore.load(0,&rec,sizeof rec,stored));
 puts("PASS RC55 real loop: no automatic program Flash writes in DEBUG, RUN, STOP or HOME");
 setView(ASM);assert(importFree("NOP\n","shutdown.asm"));setView(DEBUG);mex_resume();off();
 if(transitionPending50)tapTutorTransition47(400,285);
 assert(mex_is_stopped()&&!powerOn&&resources.flash.count==writes);
 assert(!strcmp(freeEditor->draft.name,"shutdown.asm"));clockMs+=1000;mexP4Loop();assert(!offAt&&Display::lastDedup);
 clockMs+=6000;mexP4Loop();assert(resources.flash.count==writes);
 powerOn=true;powerChangedAt=clockMs;setView(ASM);autosaveEnabled=false;
 clockMs+=10000;mexP4Loop();assert(resources.flash.count==writes);
 autosaveEnabled=true;clockMs+=15000;mexP4Loop();assert(resources.flash.count==writes);
 freeEditor->move(1);freeEditor->zoom=4;clockMs+=20000;mexP4Loop();clockMs+=20000;mexP4Loop();
 assert(resources.flash.count==writes&&!studioStore.load(0,&rec,sizeof rec,stored));
 puts("PASS RC55 POWER OFF and virtual ON retain draft, idle dedup, no Flash autosave even with old flag or cursor/zoom changes");
 setView(MEM);memoryJump(0x1500);mex_pause();
 tap(60,62);assert(editKind==EDIT_MEM_FIRST);enterHex("1500");
 tap(190,62);assert(editKind==EDIT_MEM_LAST);enterHex("15FF");
 assert(memExplorer.first==0x1500&&memExplorer.last==0x15ff);
 tap(290,62);assert(memExplorer.width==2);tap(110,145);assert(editKind==EDIT_MEM_VALUE);enterHex("1234");assert(mex_peek(0x1500)==0x12&&mex_peek(0x1501)==0x34);
 tap(290,62);assert(memExplorer.width==4);tap(110,145);enterHex("41424344");assert(mex_peek(0x1500)==0x41&&mex_peek(0x1503)==0x44);
 tap(400,62);assert(memExplorer.captured);tap(110,145);enterHex("41424345");assert(memExplorer.changed(0x1503,0x45));
 tap(510,62);assert(editKind==EDIT_MEM_FIND);enterHex("41424345");assert(memExplorer.match==0x1500);
 tap(610,62);assert(editKind==EDIT_MEM_ASCII);tap(20,280);tap(20+4*78,323);assert(!strcmp(memAscii,"AB"));tap(480,390);assert(memExplorer.match==0x1500);
 tap(680,100);assert(memExplorer.columns==8);tap(110,176);assert(editKind==EDIT_MEM_VALUE&&editTarget==0x1508);enterHex("11223344");assert(mex_peek(0x1508)==0x11&&mex_peek(0x150b)==0x44);
 draw();if(!prefix.empty())saveFrame(prefix+"/memory8.ppm");
 tap(680,100);assert(memExplorer.columns==16);draw();if(!prefix.empty())saveFrame(prefix+"/memory.ppm");
 tap(470,434);assert(editKind==EDIT_MEM_JUMP);tap(450,155);assert(mem==0x8000);tap(110,145);assert(editKind<0);
 tap(470,434);assert(editKind==EDIT_MEM_JUMP);tap(80,415);assert(!memExplorer.captured&&editKind<0);
 mex_resume();tap(570,434);assert(mex_is_stopped());
 puts("PASS RC6 actual TFT memory handlers: 8/16 columns, range, 16/32-bit BE writes, capture, HEX and ASCII search, ROM protection and jump");
 // RC7 actual hit zones, nested SD catalogue and guarded flash operations.
 setView(FILES);fileSetSort132(FileSort132::Name);fileRoot(0);
 assert(entryCount==2&&entries[0].directory&&!strcmp(entries[0].name,"Nested")&&
        !entries[1].directory&&!strcmp(entries[1].name,"Test.asm")&&!fileMore);
 draw();if(!prefix.empty())saveFrame(prefix+"/files.ppm");
 tap(390,190);assert(!strcmp(fileFolder,"/MEX68K/asm/Nested")&&entryCount==1);
 tap(120,90);assert(!strcmp(fileFolder,"/MEX68K/asm"));
 tap(390,190);assert(!strcmp(fileFolder,"/MEX68K/asm/Nested"));
 unsigned oldPC=mex_reg(MEX_PC);int oldByte=mex_peek(0x1500);tap(390,190);clockMs+=100;tap(390,190);assert(editKind==EDIT_REPLACE);
 tap(390,220);assert(view==ASM&&!strcmp(sourceSDPath,"/MEX68K/asm/Nested/Child.asm")&&mex_reg(MEX_PC)==oldPC&&mex_peek(0x1500)==oldByte);
 puts("PASS RC7/16 actual TFT nested folder, parent, single directory / double file tap, confirmation and RAM-preserving ASM import");
 setView(FILES);strcpy(fileFolder,"/MEX68K/TREE16");fileSkip=0;fileMode1321=0;fileFilter16=0;listFiles();
 assert(fileTreeTotal16==16&&fileTreeCount==7&&fileTreeTop16==0&&!strcmp(fileTree[0],"/MEX68K")&&!strcmp(fileTree[3],"/MEX68K/TREE16"));
 const auto treeRev=fileRevision;scrollTree16(3);assert(fileTreeTop16==3&&fileSkip==0&&fileRevision!=treeRev);
 fileScroll16(3);assert(fileSkip==3&&fileTreeTop16==3);
 cycleFileFilter16();assert(fileFilter16==1&&fileTotal132==15);
 cycleFileFilter16();assert(fileFilter16==2&&fileTotal132==12); // directories preserved
 fileRoot(0);assert(fileFilter16==0);
 setView(ASM);
 puts("PASS RC16 independent tree/list windows, bounded type filter and category reset (mock SD)");
 assert(studioNames[0][0]&&!studioCopySlot(0,7));
 assert(!studioRenameSlot(0,"Copy.asm")&&!strcmp(studioNames[0],"saved.asm"));
 setView(DEBUG);assert(!studioDeleteSlot(0));setView(ASM);assert(!studioDeleteSlot(0)&&studioNames[0][0]);
 puts("PASS RC55 legacy Flash copy/rename/delete refused, original intact");
 // RC8: actual source editor and shared internal storage, no interpreter substitute.
 setView(BASIC);unsigned pc8=mex_reg(MEX_PC);int byte8=mex_peek(0x1500);
 assert(importBasic8("10 PRINT 3+2\r\n20 PRINT 7\r\n"));
 assert(basicDraft.lines()==2&&mex_reg(MEX_PC)==pc8&&mex_peek(0x1500)==byte8);
 assert(!importBasic8("RUN\n")&&basicDraft.lines()==2);
 // The same direct touch/cursor/keyboard/undo implementation, not a separate line dialog.
 auto* be=syncBasicEditor34();assert(be&&be!=freeEditor);
 const auto revBefore34=basicDraft.revision;const int cw34=editorCell34(*be);
 tap(EditorLayout34::TextX+10*cw34,140);assert(be->keyboard&&be->draft.cursor==10);
 tap(525,420); // erase '3' at index 9
 assert(strstr(basicDraft.text,"PRINT +2")&&basicDraft.revision>revBefore34);
 tap(14+8*78+5,230);assert(strstr(basicDraft.text,"PRINT 9+2"));
 // Select the tail of the first line and replace using the same direct text model.
 be->move(10);be->draft.anchor=10;be->draft.mark=true;be->move(12);basicChanged34(be->insert(""));
 assert(strstr(basicDraft.text,"PRINT 9")&&mex_reg(MEX_PC)==pc8);
 tap(700,100);tap(300,235);assert(strstr(basicDraft.text,"PRINT 9+2"));
 tap(700,100);tap(550,235);assert(strstr(basicDraft.text,"PRINT 9"));
 tap(730,420);assert(!be->keyboard);
 puts("PASS RC34 TFT BASIC: exact character cursor, immediate revision, keyboard, undo/redo and RAM-preserving editing");
 const char legacy30[]="10 PRINT 42\n";
 assert(studioStore.save(9,legacy30,sizeof legacy30)); // pre-existing fixture
 char edited30[Basic8::Capacity];strcpy(edited30,basicDraft.text);
 assert(basicLoad()&&strstr(basicDraft.text,"PRINT 42"));
 const auto oldFlash30=resources.flash.count;assert(!basicSave()&&resources.flash.count==oldFlash30);
 assert(basicDraft.assign(edited30));assert(!basicSave());assert(resources.flash.count==oldFlash30);
 assert(basicLoadLegacy30()&&strstr(basicDraft.text,"PRINT 42"));
 puts("PASS RC55 BASIC legacy read-only restore, explicit Flash save refused and no writes");
 assert(studioNames[0][0]);assert(!basicTransfer());
 assert(basicDraft.assign("10 PRINT 999\n")); // explicitly dirty; a clean legacy source needs no replace prompt
 setView(FILES);fileRoot(1);assert(entryCount==1);selected=0;fileOpenTFT();assert(editKind==EDIT_REPLACE);tap(390,220);assert(view==BASIC&&strstr(basicDraft.text,"PRINT 5")&&mex_reg(MEX_PC)==pc8);
 basicNew();assert(!basicDraft.lines());assert(basicLoad());
 draw();if(!prefix.empty())saveFrame(prefix+"/rc30_basic.ppm");
 menuActionRC45(NavRC45::Action::SaveBasic);assert(studioModal==18);draw();if(!prefix.empty())saveFrame(prefix+"/rc32_basic_save.ppm");tap(720,100);assert(!studioModal);
 tap(80,140);assert(syncBasicEditor34()->keyboard);draw();if(!prefix.empty())saveFrame(prefix+"/rc30_basic_edit.ppm");tap(730,420);assert(!syncBasicEditor34()->keyboard);
 tap(550,100);assert(view==FILES&&editorPicker38==2&&!strcmp(fileFolder,"/MEX68K/examples/basic"));draw();if(!prefix.empty())saveFrame(prefix+"/rc30_basic_examples.ppm");tap(80,420);assert(view==BASIC&&!editorPicker38);
 puts("PASS RC34 BASIC explicit file dialogs, common keyboard and example selector cancel");
 setView(TERM);history8("HE");history8("DF");previous8();assert(!strcmp(input,"DF"));previous8();assert(!strcmp(input,"HE"));
 tap(395,75);assert(termAscii);tap(395,75);assert(!termAscii);
 draw();if(!prefix.empty())saveFrame(prefix+"/rc8_term.ppm");
 puts("PASS RC8 actual TFT BASIC editor, CRLF import, invalid immediate command rejected, Flash slot isolation, SD BAS import, new draft, TUTOR history and ASCII mode");
 // RC13.3: history navigation restores unfinished input; help never queues RX.
 recall133("UNSENT");resetHistoryNav133();previous8();assert(!strcmp(input,"DF"));previous8();previous8();assert(!strcmp(input,"HE"));next133();assert(!strcmp(input,"DF"));next133();assert(!strcmp(input,"UNSENT"));
 unsigned rx133=mex_pending_input();termHelp=true;termGuide=Tutor133::Count-1;tap(700,370);assert(termGuide==0);tap(50,370);assert(termGuide==Tutor133::Count-1);tap(300,370);assert(!termHelp&&!strcmp(input,Tutor133::cards[Tutor133::Count-1].command)&&mex_pending_input()==rx133);
 termHelp=true;termAscii=true;tap(300,370);assert(termHelp&&termAscii&&mex_pending_input()==rx133);termHelp=false;termAscii=false;resetHistoryNav133();
 puts("PASS RC13.3 TFT help navigation and copy-only, ASCII guard, previous/next and unfinished input restoration");
 termHelp=true;tap(340,150);assert(termCategory31==2&&Tutor133::cards[termGuide].category==2);
 const unsigned g31=termGuide;tap(700,370);assert(termGuide!=g31&&Tutor133::cards[termGuide].category==2);
 draw();if(!prefix.empty())saveFrame(prefix+"/rc31_tutor_guide.ppm");
 tap(300,370);assert(!termHelp&&mex_pending_input()==rx133);
 recall133("");termKeyPage31=0;tap(40,290);assert(!strcmp(input,"1"));
 tap(300,425);assert(termKeyPage31==1);tap(40,290);assert(!strcmp(input,"1("));
 tap(300,425);assert(termKeyPage31==2);tap(40,290);assert(!strcmp(input,"1(q"));
 tap(400,425);assert(!strcmp(input,"1(")&&mex_pending_input()==rx133);
 tap(500,425);assert(!strcmp(input,"1(q")&&mex_pending_input()==rx133);
 for(int j=0;j<3;++j)tap(190,425);assert(!*input&&mex_pending_input()==rx133);
 tap(300,425);assert(termKeyPage31==0);
 draw();if(!prefix.empty())saveFrame(prefix+"/rc31_tutor_keyboard.ppm");
 termCategory31=0;termGuide=0;
 assert(!termControl31(0));tap(395,75);assert(termAscii);tap(400,425);assert(termControls31);
 assert(!termControl31(Vintage31::ControlCount));
 draw();if(!prefix.empty())saveFrame(prefix+"/rc31_tutor_controls.ppm");
 tap(400,425);assert(!termControls31);tap(395,75);assert(!termAscii);
 puts("PASS RC31 TFT category filtering, copy only, three key pages, local clear and no RX");
 // Synthetic serial transport test: mark the session as BASIC without claiming a genuine interpreter.
 strcpy(programName,"Tiny BASIC 1.2");entryKnown=true;entryPC=0x900;mex_resume();setView(BASIC);
 assert(basicDraft.assign("10 PRINT 1\n10 PRINT 2\n"));assert(!basicTransfer()&&!basicSending&&mex_pending_input()==0);
 assert(basicDraft.assign("10 PRINT 1\n"));
 puts("PASS RC13.4 duplicate lines refuse transfer before NEW");
 assert(!basicSave());assert(basicTransfer()&&basicSending&&view==TERM);basicTransferTick(clockMs);
 assert(basicSent==4&&mex_pending_input()==4);basicTransferTick(clockMs+10001u);assert(!basicSending);
 puts("PASS RC8 serial transport: NEW queued first, no implicit RUN, RX timeout and RUN flash guard (synthetic CPU)");
 // RC9 real UI and virtual source tapes.
 mex_pause();setView(DEBUG);debugPage9=0;draw();if(!prefix.empty())saveFrame(prefix+"/rc9_regs.ppm");
 // In BASIC the register dialog must refuse mutation; then use a fresh CPU fixture for the debugger.
 auto big=reg9(0);const auto protectedD0=mex_reg(MEX_D0);tap(big.x+10,big.y+10);
 assert(editKind==EDIT_REG);enterHex("ABCDEF12");assert(mex_reg(MEX_D0)==protectedD0);
 uint8_t debugRom56[0x4000]={0,0,4,0x44,0,0,0x81,0x46};debugRom56[0x146]=0x60;debugRom56[0x147]=0xfe;
 assert(mex_init(debugRom56,sizeof debugRom56,0));mex_pause();entryKnown=false;entryPC=0;strcpy(programName,"TUTOR");
 setView(DEBUG);debugPage9=0;draw();big=reg9(0);tap(big.x+10,big.y+10);assert(editKind==EDIT_REG);enterHex("ABCDEF12");assert(mex_reg(MEX_D0)==0xabcdef12);
 puts("PASS RC56 legacy scenario: BASIC register protection and fresh non-BASIC debugger edit");
 tap(270,135);assert(debugPage9==1);draw();if(!prefix.empty())saveFrame(prefix+"/rc9_code.ppm");
 auto addr=disRows[0];bool hadBP=mex_has_breakpoint(addr);tap(100,210);clockMs+=100;tap(100,210);assert(mex_has_breakpoint(addr)!=hadBP);
 tap(460,135);assert(debugPage9==2);mem=0x1500;draw();if(!prefix.empty())saveFrame(prefix+"/rc9_dump.ppm");tap(140,215);assert(editKind==EDIT_BYTE);enterHex("66");assert(mex_peek(0x1500)==0x66);
 tap(700,135);assert(debugPage9==3);tap(500,130);assert(debugPage9==2);
 tap(700,135);assert(debugPage9==3);tap(650,335);assert(debugPage9==0);
 puts("PASS RC9 large debugger: registers, disassembly double tap BP, memory edit, compact round trip");
 // The RC9 fixed-slot front panel was replaced by the RC46 Grundig transport.
 // Exercise the current panel: explicit REC/PLAY confirmations, source isolation,
 // actual transport and readback, RUN guard and cancelled playback.
 setView(TAPE);assert(tape46Refresh());assert(basicDraft.assign("10 PRINT 123\n"));
 const auto pc9=mex_reg(MEX_PC);const auto records9=SafeSD::tapeFiles46.size();
 tap(178,272);assert(!tape46Busy());tap(178,272);assert(tape46Busy());
 clockMs+=30000;tape46Tick();assert(!tape46Busy()&&k46->rows==1&&SafeSD::tapeFiles46.size()==records9+1);
 assert(basicDraft.assign("10 PRINT 456\n"));assert(tape46Play()&&tape46Play());
 clockMs+=30000;tape46Tick();assert(view==BASIC&&strstr(basicDraft.text,"123")&&mex_reg(MEX_PC)==pc9);
 setView(TAPE);assert(tape46Refresh());assert(mex_resume());
 assert(tape46Play()&&mex_is_stopped()&&!tape46Busy()); // Grundig stops CPU before confirmation.
 assert(tape46Play());assert(basicDraft.assign("10 PRINT 999\n"));clockMs+=30000;tape46Tick();
 assert(view==TAPE&&!tape46Busy()&&!k46->buffer&&strstr(basicDraft.text,"999")&&mex_reg(MEX_PC)==pc9);
 if(!prefix.empty()){draw();saveFrame(prefix+"/rc57_tape.ppm");}
 TapeAudio9::info.rate=20000;TapeAudio9::frames=50;
 tapeSelect9("/MEX68K/tapes/OTHER.wav");assert(!TapeAudio9::info.rate&&!TapeAudio9::frames);
 puts("PASS RC57 legacy tape scenario migrated to Grundig: REC/PLAY, RUN guard, draft conflict, RAM isolation and WAV selection reset");
 // RC10: actual TFT page bounds, confirmation reset and last source import without RAM/PC mutation.
 setView(ASM);studioDialog(9);const auto pc10=mex_reg(MEX_PC);const auto ram10=mex_peek(0x2400);
 tap(60,150);assert(studioConfirm);tap(680,425);assert(academyPage10==1&&!studioConfirm);
 for(unsigned j=0;j<12;++j)tap(680,425);
 assert(academyPage10==9);draw();if(!prefix.empty())saveFrame(prefix+"/rc10_academy.ppm");
 tap(60,215);assert(!studioConfirm);tap(440,150);assert(studioConfirm&&studioSlot==73);
 tap(440,150);assert(studioModal==0&&strstr(freeEditor->draft.text,"BNE.S BOUCLE"));
 assert(mex_reg(MEX_PC)==pc10&&mex_peek(0x2400)==ram10&&!studioOpenExample(74));
 puts("PASS RC10 TFT: 10 pages, last partial page, confirmation reset, last source and unchanged RAM/PC");
 setView(FILES);strcpy(fileFolder,"/SORTTEST");fileSetSort132(1);
 assert(fileTotal132==14&&entryCount==6&&fileMore&&!strcmp(entries[0].name,"F001.ASM"));
 filePage(true);assert(!strcmp(entries[0].name,"F007.ASM"));
 filePage(true);assert(entryCount==2&&!fileMore&&!strcmp(entries[1].name,"F014.ASM"));
 tap(530,90);assert(fileSort132==FileSort132::Size&&fileSkip==0&&!strcmp(entries[0].name,"F014.ASM"));
 strcpy(fileFolder,"/SORTBIG");fileSetSort132(1);assert(fileSortFallback132&&fileMore&&entryCount==6&&!strcmp(entries[0].name,"F513.ASM"));
 puts("PASS RC13.2 TFT: global sort before pagination, size order, shared mode, explicit fallback beyond 512 entries");
 // RC13.2.1: same catalogue on TFT and HTTP, full paths survive navigation.
 setView(FILES);fileRoot(0);fileSetSort132(0);
 const auto sdWrites=SafeSD::exports91;
 tap(400,190);tap(375,430);assert(fileCatalogues1321->lists[0].count==1);
 tap(75,435);assert(fileMode1321==1&&entryCount==1);
 char favoritePath[FileBrowser7::PathSize];assert(filePath(0,favoritePath)&&!strcmp(favoritePath,"/MEX68K/asm/Test.asm"));
 unsigned idx=0;char ref[24];snprintf(ref,sizeof ref,"%lx:0",(unsigned long)fileRevision);
 assert(webFileIndex(ref,idx)&&idx==0);
 tap(75,435);assert(fileMode1321==0&&!webFileIndex(ref,idx));
 fileModeGo1321(1);selected=0;assert(openSelected(true)&&view==ASM&&!strcmp(sourceSDPath,favoritePath));
 setView(FILES);fileModeGo1321(2);assert(entryCount>=1&&filePath(0,favoritePath)&&!strcmp(favoritePath,"/MEX68K/asm/Test.asm"));
 fileModeGo1321(1);assert(fileFavorite1321(0)&&entryCount==0);
 fileRoot(0);mex_resume();tap(680,90);assert(studioModal==16);draw();
 tap(320,200);assert(mex_is_stopped());strcpy(studioInput,"child");tap(600,200);
 assert(studioModal==0&&fileMode1321==3&&entryCount==1);
 assert(filePath(0,favoritePath)&&!strcmp(favoritePath,"/MEX68K/asm/Nested/Child.asm"));
 assert(!searchPartial1321);
 selected=0;assert(openSelected(true)&&!strcmp(sourceSDPath,favoritePath));
 setView(FILES);fileRoot(0);mex_resume();assert(!fileSearch1321("child")&&fileMode1321==0);mex_pause();
 strcpy(fileFolder,"/SORTBIG");assert(fileSearch1321("F")&&searchPartial1321&&fileTotal132==12&&fileMore);
 assert(SafeSD::exports91==sdWrites);
 puts("PASS RC13.2.1 TFT/host: favorites, recent, full paths, stale references, nested search, partial limits, CPU guard, zero SD exports");
 // New SD operations: exact reference and confirmation, no overwrite or writes when running.
 fileRoot(0);fileSetSort132(0);selected=0;
 mex_resume();assert(!copyFile1322(0,"RUN.ASM")&&SafeSD::exports91==sdWrites);mex_pause();
 assert(!copyFile1322(0,"../BAD.ASM")&&!copyFile1322(0,"Test.asm")&&SafeSD::exports91==sdWrites);
 tap(500,430);assert(studioModal==17);strcpy(studioInput,"COPY.ASM");tap(600,200);
 assert(studioConfirm&&SafeSD::exports91==sdWrites);tap(600,200);
 assert(!studioModal&&SafeSD::exports91==sdWrites+1&&SafeSD::savedPath1322=="/MEX68K/asm/COPY.ASM");
 assert(!copyFile1322(0,"COPY.ASM")&&SafeSD::exports91==sdWrites+1);
 SafeSD::corruptRead1322=true;assert(!copyFile1322(0,"BADREAD.ASM")&&SafeSD::exports91==sdWrites+2);SafeSD::corruptRead1322=false;
 assert(saveVerified1322(true,"NEW.BAS","10 END\n",7)&&SafeSD::savedData1322=="10 END\n");
 setView(ASM);menuActionRC45(NavRC45::Action::SaveSd);assert(studioModal==18);strcpy(studioInput,"DRAFT.ASM");saveFolder32[0]=0;tap(600,200);assert(!studioModal&&SafeSD::savedPath1322=="/MEX68K/asm/DRAFT.ASM");
 setView(BASIC);assert(basicDraft.assign("10 PRINT 1\n"));menuActionRC45(NavRC45::Action::SaveBasic);assert(studioModal==18);strcpy(studioInput,"DRAFT.BAS");saveFolder32[0]=0;tap(600,200);assert(!studioModal&&SafeSD::savedPath1322=="/MEX68K/basic/DRAFT.BAS");
 puts("PASS RC13.2.2 TFT two-step copy, CPU guard, traversal/overwrite refusal, readback mismatch, named ASM/BASIC save");
 // RC15: TFT binary copy uses the same guarded catalogue as the Web.
 setView(FILES);fileRoot(3);selected=0;
 assert(entryCount==1&&selectedKind()==FileBrowser7::Wav);
 tap(500,430);assert(studioModal==19);draw();
 if(!prefix.empty())saveFrame(prefix+"/rc15_copy.ppm");
 strcpy(studioInput,"COPY.wav");tap(600,200);
 assert(studioConfirm&&SafeSD::extra143.empty());
 tap(600,200);assert(!studioModal&&SafeSD::size143("/MEX68K/tapes/COPY.wav")==154372);
 selected=0;mex_resume();tap(500,430);assert(studioModal==19);
 strcpy(studioInput,"RUN.wav");tap(600,200);tap(600,200);
 assert(!SafeSD::size143("/MEX68K/tapes/RUN.wav"));mex_pause();tap(720,95);SafeSD::extra143.clear();
 puts("PASS RC15 TFT binary copy: two-step confirmation, same catalogue, RUN refusal on mock SD");
 // RC13.6: actual TFT checker and immutable CPU observations for every lesson.
 uint8_t rom136[0x4000]={0,0,4,0x44,0,0,0x81,0x46};
 rom136[0x146]=0x60;rom136[0x147]=0xfe;
 for(unsigned i=0;i<studioExampleCount;++i){
    assert(mex_init(rom136,sizeof rom136,0));mex_pause();ready=true;
    assert(studioOpenExample(i)&&freeBuild(false));mex_pause();assert(freeBuild(true));
    for(unsigned j=0;j<8;++j)assert(mex_set_debug_register(MexRegister(j),0));
    assert(!academyCheck136());
    bool finished=false;
    for(unsigned j=0;j<128;++j){unsigned pc=mex_reg(MEX_PC);assert(mex_step(0));assert(mex_run(1000)>=0&&mex_is_stopped());if(pc==mex_reg(MEX_PC)){finished=true;break;}}
    assert(finished);
    unsigned before[20];for(unsigned j=0;j<20;++j)before[j]=mex_reg(MexRegister(j));
    if(!academyCheck136()){fprintf(stderr,"Academy check %u failed: %s\n",i+1,academyResult136);abort();}
    for(unsigned j=0;j<20;++j)assert(before[j]==mex_reg(MexRegister(j)));
    assert(academyProgress136.count()==i+1&&academyCheck136());
    assert(academyProgress136.count()==i+1);
 }
 assert(studioOpenExample(0)&&freeBuild(false));mex_pause();assert(freeBuild(true));
 assert(mex_step(0)&&mex_run(1000)>=0);assert(mex_step(0)&&mex_run(1000)>=0);
 assert(mex_set_debug_register(MEX_D0,99));assert(!academyCheck136()&&strstr(academyResult136,"D0"));
 assert(mex_set_debug_register(MEX_D0,5));debugPage9=0;setView(DEBUG);menu=slide=0;tap(40,20);slide=320;slideSide=1;const auto academyMenu=currentMenu39(false);unsigned checkRow=0;while(checkRow<academyMenu.count&&academyMenu.items[checkRow].action!=NavRC45::A::LessonCheck)++checkRow;assert(checkRow<academyMenu.count);tap(100,NavRC45::rowY(academyMenu,checkRow)+5);assert(strstr(academyResult136,"OK"));
 draw();if(!prefix.empty())saveFrame(prefix+"/rc136_academy.ppm");
 mex_resume();assert(!academyCheck136());mex_pause();
 assert(importFree("ORG $1400\nNOP\n","modified.asm"));assert(!academyCheck136());
 puts("PASS RC13.6 Academy: all 74 actual checks, CPU registers unchanged, duplicate score, mismatch, TFT command, RUN/source guards");
 // RC13.7: menu geometry and view-specific help on the real TFT event handler.
 setView(FILES);fileRoot(0);menu=slide=0;editKind=-1;studioModal=0;
 const auto filesMenu=NavRC45::menu(FILES,false);
 assert(filesMenu.count==3&&filesMenu.items[0].action==NavRC45::A::Recent&&filesMenu.items[1].action==NavRC45::A::Refresh&&filesMenu.items[2].action==NavRC45::A::ManageFiles26);
 tap(40,20);assert(menu==1);slide=320;slideSide=1;
 tap(20,NavRC45::rowY(filesMenu,0)+NavRC45::height(filesMenu));assert(menu==1&&view==FILES);
 tap(5,80);assert(menu==1&&view==FILES);
 tap(280,30);assert(menu==0&&view==FILES);slide=0;
 tap(760,20);assert(menu==2);slide=320;slideSide=2;
 const auto mainMenu=NavRC45::menu(FILES,true);tap(550,NavRC45::rowY(mainMenu,0)+NavRC45::height(mainMenu));assert(menu==2&&view==FILES);
 tap(550,NavRC45::rowY(mainMenu,3)+10);assert(view==BASIC&&menu==0);slide=0;
 tap(40,20);slide=320;slideSide=1;tap(200,30);assert(editKind==EDIT_HELP);draw();if(!prefix.empty())saveFrame(prefix+"/rc137_basic_help.ppm");tap(690,100);assert(editKind<0);
 setView(FILES);fileRoot(0);fileFavorite1321(0);fileModeGo1321(1);
 assert(fileMode1321==1);tap(30,195);assert(fileMode1321==1);draw();if(!prefix.empty())saveFrame(prefix+"/rc137_files.ppm");
 setView(ASM);menu=slide=0;tap(40,20);slide=320;slideSide=menu;draw();if(!prefix.empty())saveFrame(prefix+"/rc137_menu.ppm");
 puts("PASS RC13.7 TFT: matched menu hit rectangles, row gaps, close, navigation, help, current simplified menu actions, read-only path panel");
 // RC45 port preparation: actual dispatcher, not only table geometry.
 menu=slide=studioModal=0;editKind=-1;setView(ASM);
 assert(importFree("MOVEQ #3,D0\nNOP\n","menu-test.asm"));
 freeEditor->move(0);menuActionRC45(NavRC45::Action::Select);freeEditor->move(5);
 menuActionRC45(NavRC45::Action::Copy);assert(!strcmp(freeEditor->clipboard,"MOVEQ"));
 menuActionRC45(NavRC45::Action::Cut);assert(!strncmp(freeEditor->draft.text," #3",3));
 menuActionRC45(NavRC45::Action::Paste);assert(!strncmp(freeEditor->draft.text,"MOVEQ",5));
 menuActionRC45(NavRC45::Action::Learn);assert(view==LEARN&&!studioModal);
 draw();if(!prefix.empty())saveFrame(prefix+"/learn17.ppm");
 const unsigned beforeLesson=mex_reg(MEX_PC);const std::string personal(freeEditor->draft.text);
 tap(400,330);assert(learnPage47==1);tap(100,85);assert(learnTheme47==0);tap(400,130);assert(learnPage47==2&&workIndex47==1&&lesson17==1);
 assert(mex_reg(MEX_PC)==beforeLesson&&personal==freeEditor->draft.text);
 tap(80,385);assert(learnPage47==1);tap(100,430);assert(learnPage47==0);
 tap(400,110);assert(view==KNOWLEDGE);draw();if(!prefix.empty())saveFrame(prefix+"/knowledge17.ppm");
 const auto priorKnowledge=knowledge17;tap(750,100);assert(knowledge17==priorKnowledge+1);tap(100,400);assert(view==LEARN&&learnPage47==0);
 setView(SETTINGS);draw();if(!prefix.empty())saveFrame(prefix+"/settings18.ppm");
 tap(100,215);assert(settingsFamily462==3);tap(500,130);assert(settingsPage18==1);draw();if(!prefix.empty())saveFrame(prefix+"/wifi18.ppm");tap(100,100);assert(settingsPage18==0);tap(100,423);
 tap(100,100);assert(settingsFamily462==1);tap(500,230);assert(settingsPage18==2);const bool oldSwipe=pageGestures18;const auto oldRefresh=debugRefreshMs;
 tap(100,360);assert(pageGestures18!=oldSwipe);tap(500,360);assert(debugRefreshMs!=oldRefresh);tap(100,100);assert(settingsPage18==0);tap(100,423);
 tap(100,330);assert(settingsFamily462==5);tap(500,130);assert(settingsPage18==3);tap(500,360);assert(view==MEM&&memExplorer.selected==0x8000);
 setView(SETTINGS);tap(100,388);assert(settingsFamily462==6);tap(500,182);assert(settingsPage18==4);draw();if(!prefix.empty())saveFrame(prefix+"/resources18.ppm");tap(100,360);assert(view==DIAG);
 setView(SETTINGS);tap(100,388);tap(500,130);assert(view==MAINTENANCE);const auto marks=lcdMarkCount18;tap(500,175);assert(lcdMarkCount18==marks+1);tap(100,100);assert(view==DIAG);
 setView(TERM);terminal.reset();for(unsigned i=0;i<110;++i){terminal.receive('A');terminal.receive(10);}keyboard=true;termHelp=false;termOffset=0;
 const auto lastTerm=terminal.last();tap(720,145);assert(termOffset==5);tap(550,75);assert(!keyboard);tap(720,250);assert(unsigned(termOffset)==termScrollMax18());tap(550,75);assert(keyboard);tap(720,215);assert(termOffset==0&&terminal.last()==lastTerm);draw();if(!prefix.empty())saveFrame(prefix+"/terminal18.ppm");
 puts("PASS RC18 settings subpages, actual touch actions, LCD mark and terminal navigation without deleting history");
 puts("PASS RC17/47 TFT: current Academy catalog/workshop selection retains RAM and draft, knowledge navigation and six-category settings");
 setView(FILES);mex_resume();assert(SafeSD::mounted);menuActionRC45(NavRC45::Action::MountToggle);assert(SafeSD::mounted);mex_pause();
 menuActionRC45(NavRC45::Action::MountToggle);assert(!SafeSD::mounted);menuActionRC45(NavRC45::Action::MountToggle);assert(SafeSD::mounted);
 puts("PASS RC45 preparation: clipboard, Learn shortcut, manual SD mount/unmount and RUN refusal (simulated SD)");

 // RC13.8: a Web request can advance the clock and start BASIC within one loop.
 uint8_t rom138[0x4000]={0,0,4,0x44,0,0,0x81,0x46};
 rom138[0x146]=0x60;rom138[0x147]=0xfe;assert(mex_init(rom138,sizeof rom138,0));
 powerOn=ready=true;menu=slide=0;editKind=-1;studioModal=0;webUp=true;
 strcpy(programName,"Tiny BASIC 1.2");entryKnown=true;entryPC=0x900;mex_resume();setView(BASIC);
 assert(basicDraft.assign("10 PRINT 1\n"));
 web.handleHook=[&](){clockMs+=500;assert(basicTransfer());basicTransferTick(clockMs);assert(basicSent==4);};
 mexP4Loop();assert(basicSending&&basicSent==4&&mex_pending_input()==4);
 assert(resources.web.last==500000u&&perf138.touch.count>0);
 clockMs+=1000;mexP4Loop();assert(perf138.period.last>=100000u&&perf138.periodsOver100ms>0);
 basicCancel("end test");mex_pause();webUp=false;
 puts("PASS RC13.8 actual loop: delayed Web BASIC start does not cause false RX timeout; period and phase counters");
 setView(DIAG);draw();if(!prefix.empty())saveFrame(prefix+"/rc138_diag.ppm");
 // RC14.1: application hooks and store on host.
 workspace141=Workspace141::Pending{}; clockMs+=20000;
 assert(ensureCatalogues1321());
 fileCatalogues1321->lists[0]=FileShortcuts1321::List{};
 fileCatalogues1321->lists[1]=FileShortcuts1321::List{};
 academyProgress136=Academy136::Progress{};
 setView(FILES);fileRoot(0);assert(fileFavorite1321(0));
 fileRecent1321("/MEX68K/asm/Test.asm",48);
 academyProgress136.record(73);workspace141.mark(2,clockMs);
 assert(workspace141.mask==7);
 const auto oldFlash=resources.flash.count;
 mex_resume();clockMs+=12000;workspaceTick141();assert(resources.flash.count==oldFlash);
 mex_pause();setView(DEBUG);clockMs+=12000;workspaceTick141();assert(resources.flash.count==oldFlash);
 off();clockMs+=12000;workspaceTick141();assert(resources.flash.count==oldFlash);
 powerOn=true;offAt=0;setView(FILES);clockMs+=12000;workspaceTick141();assert(workspace141.mask==7);
 for(unsigned j=0;j<3;++j){clockMs+=10000;workspaceTick141();assert(workspace141.mask==7&&resources.flash.count==oldFlash);}
 assert(fileCatalogues1321->lists[0].find("/MEX68K/asm/Test.asm")>=0);
 assert(fileCatalogues1321->lists[1].items[0].bytes==48&&academyProgress136.count()==1&&academyProgress136.passed[73]);
 fileRecent1321("/MEX68K/asm/Test.asm",48);assert(workspace141.mask==7&&resources.flash.count==oldFlash);
 puts("PASS RC39 actual app: favorites/recent/Academy retained in RAM, automatic Flash saves forbidden in RUN/DEBUG/OFF/FILES");
 setView(DIAG);draw();if(!prefix.empty())saveFrame(prefix+"/rc141_diag.ppm");
 // RC19: real Web handlers, bounded queue and receiver read (synthetic ROM).
 mex_pause();setView(TERM);pressed=false;menu=slide=studioModal=0;editKind=-1;beginWeb();
 auto action19=[&](const std::string& command,bool confirm=true){web.headers["X-MEX-File-Action"]=confirm?"confirmed":"";web.args["plain"]=String(command);web.call("/studio/action",HTTP_POST);return web.code;};
 assert(action19("port2:open")==200);assert(mex_resume());
 const std::string wire="S10514004E7127\rS9031400E8\r";
 assert(action19("port2-file19:"+wire,false)==409);
 assert(action19("port2-file19:S10514004E7128\rS9031400E8\r")==400);
 assert(action19("port2-file19:"+wire)==200&&port2Queue19&&port2Size19==wire.size());
 assert(action19("port2-file19:"+wire)==409&&action19("port2:send:41")==409);
 for(unsigned i=0;i<wire.size();++i){port2Pump19();assert(port2Sent19==i+1);port2Pump19();assert(port2Sent19==i+1);assert(m68k_read_memory_8(0x10043)==(unsigned char)wire[i]);}
 assert(!port2Queue19&&port2Sent19==wire.size()&&!strcmp(port2Result19,"sent to ACIA; verify on TUTOR"));
 assert(action19("port2-file19:"+wire)==200);port2Pump19();clockMs+=11000;port2Pump19();assert(!port2Queue19&&!strcmp(port2Result19,"RX timeout"));
 m68k_read_memory_8(0x10043);assert(action19("port2-file19:"+wire)==200);mex_pause();port2Pump19();assert(!port2Queue19&&!strcmp(port2Result19,"stopped"));
 assert(mex_resume());assert(action19("port2-file19:"+wire)==200);assert(action19("port2:cancel19")==200&&!port2Queue19);assert(action19("port2-file19:"+wire)==200);setView(DEBUG);assert(!port2Queue19&&!port2Active15);mex_pause();
 puts("PASS RC19 application ACIA2 file queue: confirmation, checksum validation, exact byte delivery, busy/no overwrite, manual-send exclusion, timeout, STOP/cancel/navigation cleanup (synthetic ROM)");
 // Checkpoint Web staging guards independent of JS.
 assert(action19("checkpoint19:export",false)==409);
 assert(action19("checkpoint19:export")==200);std::string response=web.response;std::string token=response.substr(0,8);
 assert(checkpointBuffer19&&response.substr(9)=="45329");
 assert(action19("checkpoint19:export")==409);
 assert(action19("checkpoint19:read:FFFFFFFF:0")==409);
 assert(action19("checkpoint19:read:"+token+":0")==200&&web.response.size()==2048);
 assert(action19("checkpoint19:finish:"+token)==200&&!checkpointBuffer19);
 if(basicActive()){
    const auto oldPC=mex_reg(MEX_PC);const auto oldByte=mex_peek(0x1400);
    assert(action19("checkpoint19:import")==409&&!checkpointBuffer19&&basicActive()&&mex_reg(MEX_PC)==oldPC&&mex_peek(0x1400)==oldByte);
    assert(action19("tutor48:discard")==200&&!basicActive());setView(DEBUG);mex_pause();
    puts("PASS RC65 checkpoint BASIC guard, explicit TUTOR transition before restore");
 }
 assert(action19("checkpoint19:import")==200);token=web.response.substr(0,8);
 assert(action19("checkpoint19:write:"+token+":400:"+std::string(2048,'0'))==409);
 assert(action19("checkpoint19:commit:"+token)==409&&!checkpointBuffer19);
 assert(action19("checkpoint19:import")==200);clockMs+=61000;checkpointTick19();assert(!checkpointBuffer19);
 assert(action19("checkpoint19:export")==200);setView(ASM);assert(!checkpointBuffer19);
 puts("PASS RC19 application checkpoint transfer: explicit confirmation, bounded chunks, stale token, concurrent begin, incomplete commit, timeout and navigation cleanup");
 puts("PASS RC19 TFT Save dialog: actual new SD and Flash routes, cancellation, existing library confirmed open/save");
 // RC20: independent load-only and DEBUG flows, shared browse and exact address double-tap.
 setView(ASM);assert(importFree("ORG $1400\nMOVEQ #3,D0\nADDQ.L #2,D0\nBRA.S *\n","rc20.asm"));
 assert(freeBuild(false));mex_pause();assert(freeBuild(true,false)&&view==ASM&&mex_is_stopped());
 assert(runCurrent32(false)&&view==DEBUG);debugPage9=1;draw();
 assert(action19("dis-address20:1402")==200&&!disFollow&&disAddress==0x1402);
 assert(action19("dis-address20:1403")==409);
 assert(action19("dis-follow20")==200&&disFollow);
 draw();unsigned selected20=disRows[0];mex_breakpoint_clear();debugDisTap20(0);
 // Simulate a changed listing between taps: same row, different address must not toggle.
 disRows[0]=selected20+2;clockMs+=100;debugDisTap20(0);assert(!mex_breakpoint_count());
 clockMs+=100;debugDisTap20(0);assert(mex_has_breakpoint(selected20+2));mex_breakpoint_clear();
 assert(action19("debug-page20:2")==200&&debugPage9==2);
 assert(action19("mem:1403")==200&&mem==0x1400);
 assert(action19("run-to20:1402")==200);assert(mex_run(1000)>=0&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1402);
 assert(!strcmp(mex_debug_status20(),"TARGET"));
 debugPage9=1;draw();openEdit(EDIT_DIS_DETAIL,0x1404);draw();tap(380,365);
 assert(editKind<0&&mex_run(1000)>=0&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1404);
 if(!prefix.empty()){draw();saveFrame(prefix+"/rc20_debug_code.ppm");}
 puts("PASS RC20 TFT and Web handlers: separate Load/Debug, address-bound double tap, shared browse, layout, aligned dump, Run to here and exact target");

 // RC23: native Web and S19 load-only flows.
 mex_pause();setView(ASM);assert(importFree("ORG $1400\nMOVEQ #3,D0\nBRA.S *\n","rc23.asm"));
 assert(action19("asm-native")==200);
 const auto priorPC65=mex_reg(MEX_PC);const auto priorRAM65=mex_peek(0x1400);
 fprintf(stderr,"RC23 BEFORE pending=%d machine=%d basic=%d protected=%d entry=%X gen=%u objgen=%u tgen=%u edit=%d target=%d\n",transitionPending50,transitionMachine52,basicActive(),protectedObject52(),entryPC,mex_image_generation52(),objectGeneration52,machineTransitionGeneration52,editKind,int(transition50));
 const int loadStatus65=action19("asm-load");
 fprintf(stderr,"RC23 AFTER pending=%d machine=%d valid=%d protected=%d edit=%d target=%d msg=%s\n",transitionPending50,transitionMachine52,transitionContext52(),protectedObject52(),editKind,int(transition50),message);
 if(loadStatus65==202){assert(transitionPending50&&mex_reg(MEX_PC)==priorPC65&&mex_peek(0x1400)==priorRAM65);tapTutorTransition47(400,285);}else assert(loadStatus65==200);
 fprintf(stderr,"RC23 diag load=%d pending=%d machine=%d outcome=%d view=%d stop=%d pc=%X msg=%s\n",loadStatus65,transitionPending50,transitionMachine52,transitionOutcome51,view,mex_is_stopped(),mex_reg(MEX_PC),message);
 assert(view==ASM&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1400);
 assert(action19("asm-debug23")==200&&view==DEBUG&&mex_is_stopped());
 web.args["plain"]=String("S10514004E7127\nS9031400E8\n");web.call("/studio/load-ram23",HTTP_POST);assert(web.code==409);
 setView(ASM);web.args["plain"]=String("S10514004E7127\nS9031400E8\n");web.headers["X-MEX-File-Action"]="confirmed";web.call("/studio/load-ram23",HTTP_POST);if(web.code==202){assert(transitionMachine52);tapTutorTransition47(400,285);}else assert(web.code==200);assert(view==ASM&&mex_reg(MEX_PC)==0x1400&&mex_is_stopped());
 web.call("/studio/load",HTTP_POST);assert(web.code==202&&transitionMachine52);tapTutorTransition47(400,285);assert(view==DEBUG&&mex_is_stopped());
 puts("PASS RC23 Web: separate native load/debug and S19 load-only; STOP and view guards");
 const uint8_t sub23[]={0x61,0x04,0x4e,0x71,0x60,0xfe,0x52,0x80,0x4e,0x75};
 assert(mex_load(0x1400,sub23,sizeof sub23,0x1400));mex_breakpoint_clear();mex_conditional_clear();
 assert(mex_set_debug_register(MEX_D0,0));assert(mex_step(0));mex_run(1000);assert(mex_reg(MEX_PC)==0x1406);
 menuActionRC45(NavRC45::A::StepOut23);assert(editKind==EDIT_STEP_OUT23);draw();if(!prefix.empty())saveFrame(prefix+"/rc23_stepout.ppm");
 tap(550,365);assert(editKind<0&&mex_is_stopped()&&mex_reg(MEX_PC)==0x1406);
 menuActionRC45(NavRC45::A::StepOut23);if(!prefix.empty()){draw();saveFrame(prefix+"/rc26_stepout.ppm");}tap(150,365);assert(editKind<0&&!mex_is_stopped());mex_run(1000);
 assert(mex_is_stopped()&&mex_reg(MEX_PC)==0x1402&&mex_reg(MEX_D0)==1);
 assert(mex_set_debug_register(MEX_PC,0x1400));assert(mex_step(0));mex_run(1000);assert(mex_reg(MEX_PC)==0x1406);
 assert(action19("step-out23",false)==409&&mex_is_stopped());assert(action19("step-out23")==200);mex_run(1000);assert(mex_is_stopped()&&mex_reg(MEX_PC)==0x1402);
 puts("PASS RC23 STEP OUT: TFT confirmation/cancel, Web explicit confirmation, RTS return and STOP");
 assert(mex_set_debug_register(MEX_PC,0x1400));assert(mex_set_debug_register(MEX_D0,0));
 openEdit(EDIT_BP_LIST);tap(580,415);assert(editKind==EDIT_COND23);draw();if(!prefix.empty())saveFrame(prefix+"/rc23_cond.ppm");
 tap(150,170);assert(editKind==EDIT_COND_ADDRESS23);enterHex("1406");assert(editKind==EDIT_COND23&&condAddr23==0x1406);
 tap(500,235);assert(editKind==EDIT_COND_VALUE23);enterHex("0");assert(editKind==EDIT_COND23);tap(150,375);assert(editKind==EDIT_BP_LIST&&mex_conditional_address()==0x1406&&mex_conditional_reg()==MEX_D0);
 editKind=-1;assert(mex_resume());mex_run(1000);assert(mex_is_stopped()&&mex_conditional_hit()&&mex_reg(MEX_PC)==0x1406);
 assert(action19("cond-set23:001402:0:6:00000001")==200&&mex_conditional_compare()==MEX_COND_SLT);
 assert(action19("watch-range27:2:2:4:001500")==200&&mex_watchpoint_width27(2)==4);
 assert(action19("watch-range27:2:2:3:001500")==409&&mex_watchpoint_width27(2)==4);
 assert(action19("watch:2:0:001500")==200);
 puts("PASS RC27 TFT width cycle and native Web signed condition/range validation");
 assert(action19("cond-set23:001402:0:5:00000001")==200&&mex_conditional_address()==0x1402&&mex_conditional_compare()==MEX_COND_GE);
 assert(action19("cond-set23:001403:0:5:00000001")==409);assert(action19("cond-set23:001402:0:A:00000001")==409);
 assert(mex_resume());mex_run(1000);assert(mex_is_stopped()&&mex_conditional_hit()&&mex_reg(MEX_PC)==0x1402);
 assert(action19("cond-clear23")==200&&mex_conditional_address()==UINT32_MAX);
 assert(mex_breakpoint_set(0x1404,1)==1&&mex_watchpoint_set_slot(0,0x1500,2));
 assert(action19("cond-set23:001402:0:0:00000001")==200);
 openEdit(EDIT_BP_LIST);tap(150,415);assert(editKind==EDIT_CLEAR_BP23);tap(550,365);assert(editKind<0&&mex_breakpoint_count()==1);
 openEdit(EDIT_BP_LIST);tap(150,415);tap(150,365);assert(editKind==EDIT_BP_LIST&&!mex_breakpoint_count()&&mex_conditional_address()==UINT32_MAX&&mex_watchpoint_slot_mode(0)==2);
 editKind=-1;assert(mex_breakpoint_set(0x1404,1)==1);assert(action19("bp-clear23",false)==409&&mex_breakpoint_count()==1);assert(action19("bp-clear23")==200&&!mex_breakpoint_count()&&mex_watchpoint_slot_mode(0)==2);
 puts("PASS RC23 conditional BP: TFT settings, actual hit on fetch, Web unsigned compare, invalid address/operator, clear BP confirmation and retained watchpoint");
 // RC24: mixed-length source navigation using the actual assembled bytes.
 mex_pause();setView(ASM);
 assert(importFree("ORG $1400\nMOVE.L #$12345678,D0\nNOP\nBRA.S *\n","nav24.asm"));
 assert(freeBuild(false));mex_pause();assert(freeBuild(true));
 assert(action19("dis-address20:001406")==200);
 assert(action19("dis-prev20")==200&&disAddress==0x1400);
 assert(action19("dis-next20")==200&&disAddress==0x1406);
 assert(action19("dis-prev20")==200&&disAddress==0x1400);
 assert(action19("dis-next20")==200&&disAddress==0x1406);
 assert(mex_poke(0x1400,0x4e));assert(mex_poke(0x1401,0x71));
 assert(action19("dis-prev20")==200&&disAddress==0x1404);
 assert(strstr(message,"non verifiee")||strstr(message,"unverified"));
 memExplorer.first=0x2000;memExplorer.last=0x3000;
 assert(mex_set_debug_register(MEX_PC,0x1406));menuActionRC45(NavRC45::A::PcMemory);
 assert(mem==0x1400&&debugPage9==2);
 puts("PASS RC24 shared debugger navigation, modified-byte refusal and independent dump");
 setView(FILES);assert(action19("files-info24")==200);assert(strstr(message,"1 MiB"));
 assert(mex_resume());assert(action19("files-info24")==409);mex_pause();
 puts("PASS RC24 shared SD diagnostics STOP guard");
 // RC26: actual UI dispatcher, all 13 screens, transitions and GT911 mapped release.
 for(unsigned v=0;v<NavRC45::ScreenCount;++v){
    setView(View(v));menu=slide=studioModal=0;editKind=-1;
    tap(0,0);assert(menu==1);slide=48;slideSide=1;
    tap(799,47);assert(menu==2&&slide==0);slide=192;slideSide=2;
    menu=0;tap(0,47);assert(menu==1&&slide==0);
 }
 menu=slide=studioModal=0;setView(HOME);cal.ax=cal.ay=1;cal.bx=cal.by=0;cal.swap=0;pressed=false;calibrating=false;
 Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={80,40};touchTick();
 Touch::next26.raw={95,52};touchTick();Touch::next26.down=false;Touch::next26.count=0;touchTick();assert(menu==1&&view==HOME);
 menu=slide=0;Touch::next26={};
 puts("PASS RC26 TFT all screens: corner taps, opposite during animation, reopen while closing, calibrated release drift");
 setView(FILES);fileRoot(0);assert(fileMode1321==0);
 if(!prefix.empty()){menu=slideSide=1;slide=320;draw();saveFrame(prefix+"/rc26_files_menu.ppm");menu=slide=0;}
 menuActionRC45(NavRC45::A::ManageFiles26);assert(studioModal==21);if(!prefix.empty()){draw();saveFrame(prefix+"/rc26_manage.ppm");}tap(100,160);assert(studioModal==22);
 strcpy(studioInput,"PROJECT");if(!prefix.empty()){draw();saveFrame(prefix+"/rc26_mkdir.ppm");}tap(600,200);assert(studioConfirm&&SafeSD::folders26.empty());
 tap(600,200);assert(!studioModal&&SafeSD::folders26.count("/MEX68K/asm/PROJECT"));
 char cmd26[80];snprintf(cmd26,sizeof cmd26,"mkdir26:%08lX:WEB",(unsigned long)fileRevision);
 assert(action19(cmd26,false)==409);assert(action19(cmd26)==200&&SafeSD::folders26.count("/MEX68K/asm/WEB"));assert(action19(cmd26)==409);
 setView(FILES);fileRoot(3);assert(!fileMode1321);unsigned index26=0;
 for(unsigned i=0;i<entryCount;++i)if(!strcmp(entries[i].name,"K7-09.wav"))index26=i;
 assert(fileAction143(index26,'c',"RC26.wav"));
 for(unsigned i=0;i<entryCount;++i)if(!strcmp(entries[i].name,"RC26.wav"))selected=i;
 assert(selected>=0);menuActionRC45(NavRC45::A::ManageFiles26);tap(100,240);assert(studioModal==23);
 strcpy(studioInput,"RC26NEW.wav");tap(600,200);assert(studioConfirm);tap(600,200);assert(!studioModal&&SafeSD::size143("/MEX68K/tapes/RC26NEW.wav")==154372);
 for(unsigned i=0;i<entryCount;++i)if(!strcmp(entries[i].name,"RC26NEW.wav"))selected=i;
 assert(selected>=0);menuActionRC45(NavRC45::A::ManageFiles26);tap(100,320);assert(studioModal==24);tap(600,200);assert(studioConfirm);tap(600,200);assert(!studioModal&&!SafeSD::size143("/MEX68K/tapes/RC26NEW.wav"));
 puts("PASS RC26 TFT mkdir, rename, delete confirmed; Web mkdir stale reference and confirmation refused (mock SD)");
 // Recovery dialog: no publication on first confirmation; then explicit call.
 for(unsigned i=0;i<entryCount;++i)if(!strcmp(entries[i].name,"K7-09.wav"))selected=i;
 menuActionRC45(NavRC45::A::ManageFiles26);tap(100,395);assert(studioModal==25);
 strcpy(studioInput,"RECOVER28.wav");if(!prefix.empty()){draw();saveFrame(prefix+"/rc28_recover.ppm");}
 tap(600,200);assert(studioConfirm&&!SafeSD::size143("/MEX68K/tapes/RECOVER28.wav"));
 tap(600,200);assert(!studioModal&&SafeSD::size143("/MEX68K/tapes/RECOVER28.wav")==154372);
 puts("PASS RC28 TFT recovery dialog and explicit confirmation (mock SD)");

 setView(FILES);fileRoot(0);snprintf(fileFolder,sizeof fileFolder,"/MEX68K/asm/PROJECT");listFiles();
 setView(ASM);assert(importFree("ORG $1400\nNOP\n","save26.asm"));
 // RC36+ replaced the RC26 root/last toggle with a directory picker.
 // Exercise the real picker, retaining the exact nested publication and no-overwrite assertions below.
 saveDialog1322(false);tap(700,420);assert(studioModal==28);
 unsigned projectRow68=saveCount36;for(unsigned i=0;i<saveCount36;++i)if(!strcmp(saveRows36[i].name,"PROJECT"))projectRow68=i;
 assert(projectRow68<saveCount36);tap(50,165+38*projectRow68);assert(!strcmp(saveFolder32,"/MEX68K/asm/PROJECT"));
 tap(500,400);assert(studioModal==18);strcpy(studioInput,"NEW.ASM");if(!prefix.empty()){draw();saveFrame(prefix+"/rc26_save_nested.ppm");}tap(600,200);assert(!studioModal);
 assert(SafeSD::savedPath1322=="/MEX68K/asm/PROJECT/NEW.ASM");
 assert(action19("sd-save-folder26:/MEX68K/asm/OTHER|WEB.ASM")==409);
 assert(action19("sd-save-folder26:/MEX68K/asm/PROJECT|WEB.ASM",false)==409);
 assert(action19("sd-save-folder26:/MEX68K/asm/PROJECT|WEB.ASM")==200);
 assert(SafeSD::savedPath1322=="/MEX68K/asm/PROJECT/WEB.ASM");
 assert(action19("sd-save-folder26:/MEX68K/asm/PROJECT|WEB.ASM")==409);
 puts("PASS RC26 nested save TFT/Web, stale destination, confirmation and overwrite denial");
 menuActionRC45(NavRC45::A::RecoverSource28);assert(studioModal==26);
 strcpy(studioInput,"RECOVER28.ASM");tap(600,200);assert(studioConfirm);
 tap(600,200);assert(!studioModal&&SafeSD::savedPath1322=="/MEX68K/asm/RECOVER28.ASM");
 setView(BASIC);basicDraft.assign("10 PRINT 1\n");
 assert(action19("sd-recover28:/MEX68K/basic|RECOVER28.BAS",false)==403);
 assert(action19("sd-recover28:/MEX68K/basic|RECOVER28.BAS")==200);
 assert(SafeSD::savedPath1322=="/MEX68K/basic/RECOVER28.BAS");
 puts("PASS RC28 TFT ASM source recovery and Web BASIC recovery confirmation (mock SD)");


 mex_pause();setView(ASM);
 assert(importFree("ORG $1400\nMOVEQ #1,D0\nBRA.S *\n","A.ASM"));
 assert(!freeBuild(true,false));
 assert(freeBuild(false)&&asm32.canLoad());
 assert(freeBuild(true,false)&&asm32.matches()&&!ramUncertain32);
 assert(!strcmp(programName,"A.ASM"));
 assert(importFree("ORG $1500\nMOVEQ #2,D0\nBRA.S *\n","B.ASM"));
 assert(!strcmp(programName,"A.ASM")&&!asm32.matches()&&!freeBuild(true,false));
 assert(!runCurrent32(true));
 assert(freeAddressLine(0x1400)==2 && freePCLine()==0);
 assert(freeBuild(false) && freeAddressLine(0x1400)==2);
 assert(!strcmp(loadedSource33->text,"ORG $1400\nMOVEQ #1,D0\nBRA.S *\n"));
 setView(DEBUG);debugSource();assert(view==ASM&&studioModal==27);
 assert(!strcmp(freeEditor->draft.name,"B.ASM"));draw();
 if(!prefix.empty())saveFrame(prefix+"/rc33_loaded_source.ppm");
 studioModalTap(700,95);assert(view==DEBUG&&studioModal==0);
 puts("PASS RC33 independent loaded source and read-only PC navigation, draft preserved");
 assert(freeBuild(true,false)&&!strcmp(programName,"B.ASM"));
 assert(mex_poke(0x1500,0x4e));assert(!runCurrent32(true)&&ramUncertain32);
 puts("PASS RC32 ASM source / build / RAM revisions, stale launch denial, full-image check");
 // Actual GT911 sample dispatch under identity calibration, for both languages.
 const auto gesturePC=mex_reg(MEX_PC);const unsigned gestureWrites=resources.flash.count;
 for(bool basic:{false,true}){
    setView(basic?BASIC:ASM);menu=slide=studioModal=0;editorMenu34=false;
    if(basic)assert(importBasic8("10 PRINT 123\n20 PRINT 2\n30 PRINT 3\n"));
    else assert(importFree("ORG $1400\nMOVEQ #3,D0\nNOP\n","TOUCH.ASM"));
    auto* e=basic?syncBasicEditor34():freeEditor;assert(e);e->keyboard=false;e->zoom=2;
    Touch::next26={};Touch::next26.down=true;Touch::next26.count=2;Touch::next26.raw={150,150};Touch::next26.second={250,170};touchTick();
    Touch::next26.second={310,180};touchTick();assert(e->zoom==3&&!e->keyboard);
    Touch::next26.count=1;touchTick();Touch::next26={};touchTick();assert(!e->keyboard);
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={EditorLayout34::TextX+3*editorCell34(*e),140};touchTick();
    Touch::next26={};touchTick();assert(e->keyboard&&e->draft.cursor==3);
    if(!prefix.empty()){draw();saveFrame(prefix+(basic?"/rc34_basic_keyboard.ppm":"/rc34_asm_keyboard.ppm"));}
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={EditorLayout34::TextX+4*editorCell34(*e),140};touchTick();clockMs+=700;
    Touch::next26={};touchTick();assert(editorContext34&&e->draft.mark&&e->hi()>e->lo());
    if(!prefix.empty()){draw();saveFrame(prefix+(basic?"/rc34_basic_context.ppm":"/rc34_asm_context.ppm"));}
    tap(700,100);assert(!editorContext34&&!e->draft.mark);tap(730,420);assert(!e->keyboard);
    if(!prefix.empty()){draw();saveFrame(prefix+(basic?"/rc34_basic.ppm":"/rc34_asm.ppm"));}
    // The alpha and symbol pages have one-tap switching and full printable ASCII.
    bool coverage[127]{};coverage[' ']=true;
    for(unsigned page=0;page<3;++page){editorSetPage34(*e,page);for(unsigned i=0;i<40;++i){char k[2];const char* v=editorKey34(*e,basic,i,k);if(*v)coverage[(unsigned char)*v]=true;}}
    for(int c=32;c<=126;++c)assert(coverage[c]);editorSetPage34(*e,0);
    // Swipe vertically over a long document and horizontally over a long line.
    std::string longText;
    for(unsigned i=1;i<=20;++i){longText+=basic?std::to_string(i*10)+" REM ":"; ";longText+=std::string(80,'X')+"\n";}
    if(basic)assert(importBasic8(longText.c_str()));else assert(importFree(longText.c_str(),"SCROLL.ASM"));
    e=basic?syncBasicEditor34():freeEditor;e->keyboard=false;e->top=e->left=0;
    const auto revision=basic?basicDraft.revision:asm32.revision;
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={300,350};touchTick();Touch::next26.raw={300,190};touchTick();Touch::next26={};touchTick();assert(e->top>0&&!e->keyboard);
    Touch::next26.down=true;Touch::next26.count=1;Touch::next26.raw={400,170};touchTick();Touch::next26.raw={120,170};touchTick();Touch::next26={};touchTick();assert(e->left>0&&!e->keyboard);
    assert((basic?basicDraft.revision:asm32.revision)==revision);
    if(basic)assert(importBasic8("10 PRINT 123\n20 PRINT 2\n30 PRINT 3\n"));
 }

 assert(mex_reg(MEX_PC)==gesturePC&&resources.flash.count==gestureWrites);
 // Incomplete BASIC remains visible and blocks storage/transfer, without losing the source.
 setView(BASIC);auto* e34=syncBasicEditor34();e34->move(0);basicChanged34(e34->del());
 assert(!basicCanonical34()&&!basicSave()&&!basicLoad32()&&strstr(basicDraft.text,"0 PRINT 123"));
 assert(basicDraft.text[0]=='0');basicChanged34(e34->undo());assert(basicCanonical34(true));
 assert(!strcmp(basicDraft.text,"10 PRINT 123\n20 PRINT 2\n30 PRINT 3\n"));
 assert(mex_reg(MEX_PC)==gesturePC&&resources.flash.count==gestureWrites);
 puts("PASS RC34 shared GT911 sample dispatch: pinch, release suppression, direct tap, long press, compact contextual selection, vertical/horizontal swipe, printable ASCII; incomplete BASIC preserved and blocked from storage/transfer");
  return 0;}

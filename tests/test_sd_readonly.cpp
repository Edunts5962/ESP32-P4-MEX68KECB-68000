#include "Cassette46.h"
// Actual driver compiled against a deterministic, fake SD and FatFs. No real SD is accessed.
#include "P4_ReadOnlySD.h"
#include "diskio_impl.h"
#include "driver/sdmmc_host.h"
#include "sdmmc_cmd.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <array>
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "FileOps143.h"
#include "CapturePolicy59.h"
SerialStub Serial;
void SerialStub::println(const char*){}
static const ff_diskio_impl_t* disk=nullptr;
static bool shortFat59=false,failSessionMkdir59=false;
static unsigned failPhysicalRead59=0, failedPhysicalReads59=0, failStat59=0;
static bool probeCaptureStat59=false, failPhysicalWrite59=false;
static unsigned writeAttempts59=0;
static bool physicalCapture59=false, dirtyWindow59=false;
static unsigned failWriteAt59=0,maxWriteChunk59=0,detachCount59=0,writeSync59=0,writeClose59=0;
static std::string captureDirMock59;
static std::vector<std::pair<std::string,bool>> captureEntriesMock59;
static bool failMount=false, fileExists=false, failWrite=false;static size_t widths[2]={0,4};static unsigned physicalWrites=0,reads=0,openMode=0;
static std::array<uint8_t,512*32> media{};
static std::map<std::string,std::vector<uint8_t>> files143;
static bool badRead143=false, failRename27=false, failSync27=false, badStage27=false, failClose27=false;
static std::set<std::string> folders26={"0:/MEX68K/asm","0:/MEX68K/tapes"};
FRESULT f_mkdir(const char* p){assert(disk->status(0)==0);if(failSessionMkdir59&&strstr(p,"/SESSION_"))return FR_WRITE_PROTECTED;if(failWrite||folders26.count(p))return FR_DISK_ERR;if(failPhysicalWrite59&&strstr(p,"/SESSION_")){BYTE b[512]={};return disk->write(0,b,30,1)==RES_OK?FR_OK:FR_DISK_ERR;}folders26.insert(p);++physicalWrites;return FR_OK;}
static bool isBinary143(const char* p) { return !strncmp(p,"0:/MEX68K/CAPTURES/",19)||!strncmp(p,"0:/MEX68K/tapes/",16)||!strncmp(p,"0:/MEX68K/asm/",14)||!strncmp(p,"0:/MEX68K/basic/",16); }
FRESULT f_stat(const char* p,FILINFO* info) {
    // Model FatFs moving a dirty metadata window after a failed transfer.
    if(dirtyWindow59){BYTE b[512]={};if(disk->write(0,b,30,1)!=RES_OK)return FR_DISK_ERR;dirtyWindow59=false;}
    if(probeCaptureStat59&&!strcmp(p,"0:/MEX68K/CAPTURES")){
        if(failStat59){--failStat59;return FR_DISK_ERR;}
        BYTE temp[512];if(disk->read(0,temp,0,1)!=RES_OK)return FR_DISK_ERR;
    }

    if(shortFat59&&strstr(p,"/SESSION_"))return FR_INVALID_NAME;
    if(folders26.count(p)){strcpy(info->fname,strrchr(p,'/')+1);info->fattrib=AM_DIR;info->fsize=0;return FR_OK;}
    auto it=files143.find(p); if(it==files143.end())return FR_NO_FILE;
    strcpy(info->fname,strrchr(p,'/')+1);info->fattrib=0;info->fsize=it->second.size();return FR_OK;
}
FRESULT f_lseek(FIL* f,FSIZE_t n){if(n>f->length)return FR_DISK_ERR;f->pos=n;return FR_OK;}
FRESULT f_rename(const char* from,const char* to){assert(disk->status(0)==0);auto it=files143.find(from);if(failRename27)return FR_DISK_ERR;if(it==files143.end()||files143.count(to))return FR_NO_FILE;files143[to]=it->second;files143.erase(it);++physicalWrites;return FR_OK;}
FRESULT f_unlink(const char* p){assert(disk->status(0)==0);if(!files143.erase(p))return FR_NO_FILE;++physicalWrites;return FR_OK;}

void ff_diskio_register(BYTE p,const ff_diskio_impl_t*d){assert(p==0);disk=d;}
int ff_diskio_get_drive(BYTE*p){*p=0;return 0;}
int sdmmc_host_init(){return 0;}
int sdmmc_host_init_slot(int s,const sdmmc_slot_config_t*c){assert(s==0&&c->clk==43&&c->cmd==44&&c->d0==39&&c->d3==42);widths[s]=4;return 0;}
size_t sdmmc_host_get_slot_width(int s){return widths[s];}
int sdmmc_card_init(const sdmmc_host_t*h,sdmmc_card_t*c){assert(h->slot==0&&h->max_freq_khz==10000);c->csd.capacity=32;c->csd.sector_size=512;return 0;}
int sdmmc_read_sectors(sdmmc_card_t*,void*b,size_t sec,size_t n){assert(sec+n<=32);++reads;if(failPhysicalRead59){--failPhysicalRead59;++failedPhysicalReads59;return -1;}memcpy(b,media.data()+sec*512,n*512);return 0;}
int sdmmc_write_sectors(sdmmc_card_t*,const void*b,size_t sec,size_t n){++writeAttempts59;if(physicalCapture59)maxWriteChunk59=std::max(maxWriteChunk59,unsigned(n));if(failPhysicalWrite59||(failWriteAt59&&writeAttempts59==failWriteAt59)){if(physicalCapture59)dirtyWindow59=true;return -1;}++physicalWrites;memcpy(media.data()+sec*512,b,n*512);return 0;}
int sd_pwr_ctrl_new_on_chip_ldo(const sd_pwr_ctrl_ldo_config_t*p,sd_pwr_ctrl_handle_t*h){assert(p->ldo_chan_id==4);*h=(void*)1;return 0;}
const char*esp_err_to_name(int){return "MOCK";}
FRESULT f_getfree(const char*,DWORD* n,FATFS** f){static FATFS volume;assert(disk->status(0)==STA_PROTECT);*n=2;*f=&volume;return FR_OK;}
FRESULT f_mount(FATFS*f,const char*,BYTE){if(!f){++detachCount59;dirtyWindow59=false;return FR_OK;}assert(disk&&disk->init(0)==STA_PROTECT);return failMount?FR_DISK_ERR:FR_OK;}
FRESULT f_open(FIL*f,const char*p,BYTE mode){openMode=mode;
 if(isBinary143(p)){
    if(mode==(FA_WRITE|FA_CREATE_NEW)){assert(disk->status(0)==0);if(files143.count(p))return FR_NO_FILE;files143[p]={};}
    else if(mode!=FA_READ||!files143.count(p))return FR_NO_FILE;
    strcpy(f->path,p);f->pos=0;f->length=files143[p].size();return FR_OK;
 }
 if(mode==(FA_WRITE|FA_CREATE_NEW)){
    assert(disk->status(0)==0);
    if(strcmp(p,"0:/MEX68K/asm/NEW.ASM")||fileExists)return FR_NO_FILE;
    fileExists=true;f->length=0;return FR_OK;
 }
 assert(mode==(FA_READ|FA_OPEN_EXISTING));if(strcmp(p,"0:/MEX68K/rom/tutor13.bin"))return FR_NO_FILE;f->length=16384;return FR_OK;}
FRESULT f_read(FIL* f,void*b,UINT n,UINT*got){
 if(isBinary143(f->path)){auto& v=files143[f->path];if(f->pos+n>v.size())return FR_DISK_ERR;memcpy(b,v.data()+f->pos,n);f->pos+=n;*got=n;if(((badRead143&&strstr(f->path,"BAD.wav"))||(badStage27&&(strstr(f->path,".MEX27-PENDING")||strstr(f->path,".MEX28-PENDING"))))&&n)static_cast<uint8_t*>(b)[0]^=1;return FR_OK;}
 assert(n==media.size());*got=n;return disk->read(0,(BYTE*)b,0,32)==RES_OK?FR_OK:FR_DISK_ERR;}
FRESULT f_close(FIL* f){if(physicalCapture59&&strstr(f->path,".PENDING"))++writeClose59;return failClose27&&(strstr(f->path,".MEX27-PENDING")||strstr(f->path,".MEX28-PENDING"))?FR_DISK_ERR:FR_OK;}
FRESULT f_write(FIL* f,const void* b,UINT n,UINT* got){
    assert(disk->status(0)==0);if(failWrite){*got=0;return FR_DISK_ERR;}
    if(isBinary143(f->path)){
        auto& v=files143[f->path];const auto* p=static_cast<const uint8_t*>(b);
        if(physicalCapture59&&strstr(f->path,".PENDING")){
            *got=0;assert(n%512==0&&n<=media.size());
            // FatFs supplies a multi-sector block; actual driver must split it.
            if(disk->write(0,p,0,n/512)!=RES_OK)return FR_DISK_ERR;
        }
        v.insert(v.end(),p,p+n);f->length=v.size();f->pos+=n;*got=n;++physicalWrites;return FR_OK;
    }
    BYTE sector[512]{};assert(n<=sizeof sector);memcpy(sector,b,n);*got=n;
    return disk->write(0,sector,31,1)==RES_OK?FR_OK:FR_DISK_ERR;
}
FRESULT f_sync(FIL* f){if(physicalCapture59&&strstr(f->path,".PENDING"))++writeSync59;if(failSync27)return FR_DISK_ERR;return disk->ioctl(0,CTRL_SYNC,nullptr)==RES_OK?FR_OK:FR_DISK_ERR;}
FRESULT f_opendir(FF_DIR*,const char* path){
    captureDirMock59.clear();captureEntriesMock59.clear();
    if(!strncmp(path,"0:/MEX68K/CAPTURES",18)){
        captureDirMock59=path;std::string prefix=captureDirMock59+"/";
        for(const auto& item:folders26)if(item.rfind(prefix,0)==0&&item.find('/',prefix.size())==std::string::npos)captureEntriesMock59.emplace_back(item.substr(prefix.size()),true);
        for(const auto& item:files143)if(item.first.rfind(prefix,0)==0&&item.first.find('/',prefix.size())==std::string::npos)captureEntriesMock59.emplace_back(item.first.substr(prefix.size()),false);
    }return FR_OK;
}
FRESULT f_closedir(FF_DIR*){return FR_OK;}
FRESULT f_readdir(FF_DIR*d,FILINFO*i){if(!captureDirMock59.empty()){
    if(size_t(d->n)>=captureEntriesMock59.size()){i->fname[0]=0;return FR_OK;}
    auto item=captureEntriesMock59[d->n++];strcpy(i->fname,item.first.c_str());i->fattrib=item.second?AM_DIR:0;i->fsize=item.second?0:files143[captureDirMock59+"/"+item.first].size();return FR_OK;
}if(d->n++==0){strcpy(i->fname,"test.s19");i->fsize=10;i->fattrib=0;}else if(d->n==2){strcpy(i->fname,"Nested");i->fsize=0;i->fattrib=AM_DIR;}else i->fname[0]=0;return FR_OK;}
int main(int argc,char** argv){for(size_t i=0;i<media.size();++i)media[i]=uint8_t(i*19);const auto original=media;assert(SafeSD::lockForNetwork());SafeSD::networkStarted();assert(SafeSD::mount());assert(disk->status(0)&STA_PROTECT);puts("PASS mock SD mount reports write protection and uses slot 0 / correct GPIO");
 { FIL f{}; SafeSD::Entry outside[1]; const unsigned before=reads;
 assert(!SafeSD::openRead(f,"/tutor13.bin"));
 assert(!SafeSD::openRead(f,"/MEX68K_OTHER/a.asm"));
 assert(!SafeSD::openRead(f,"/MEX68K/../a.asm"));
 assert(!SafeSD::openRead(f,"/MEX68K/asm/.. /a.asm"));
 assert(!SafeSD::openRead(f,"/MEX68K/asm//a.asm"));
 assert(SafeSD::list("/",outside,1,0,true)==0);
 assert(SafeSD::list("/OTHER",outside,1,0,true)==0);
 assert(reads==before); puts("PASS RC36 driver rejects foreign roots and traversal before file read"); }
 std::array<uint8_t,16384> rom{};assert(SafeSD::readExact("/MEX68K/rom/tutor13.bin",rom.data(),rom.size()));assert(rom==original&&reads>0&&openMode==FA_READ);assert(!SafeSD::readExact("/MEX68K/rom/tutor13.bin",rom.data(),1));assert(!SafeSD::readExact("/MEX68K/rom/absent.bin",rom.data(),rom.size()));puts("PASS exact ROM path, size, read-only open, missing/truncated ROM rejected");
 uint64_t free24=0;unsigned probe24=0;assert(SafeSD::space24(free24)&&free24==8192);assert(SafeSD::readProbe24(rom.data(),rom.size(),probe24)&&probe24==rom.size()&&rom==original);assert(physicalWrites==0&&disk->status(0)==STA_PROTECT);puts("PASS RC24 SD space and bounded read probe: no physical writes");
 uint8_t bytes[512]={};assert(disk->write(0,bytes,0,1)==RES_WRPRT);assert(disk->ioctl(0,CTRL_TRIM,nullptr)==RES_WRPRT);assert(disk->ioctl(0,255,nullptr)==RES_WRPRT);assert(SafeSD::rejected==3&&physicalWrites==0&&media==original);puts("PASS write and TRIM refused, simulated media byte-identical");
 assert(disk->read(0,bytes,32,1)==RES_PARERR);assert(disk->read(0,bytes,0,0)==RES_PARERR);assert(disk->read(0,nullptr,0,1)==RES_PARERR);puts("PASS invalid sector reads refused");
 SafeSD::Entry e[2];assert(SafeSD::list("/MEX68K/s19",e,2,0)==1&&!strcmp(e[0].name,"test.s19"));assert(SafeSD::list("/MEX68K/s19",e,2,0,true)==2&&!e[0].directory&&e[1].directory&&!strcmp(e[1].name,"Nested"));assert(SafeSD::list("/MEX68K/s19",e,2,1,true)==1&&e[0].directory);puts("PASS RC7 actual SD driver directory listing and paging on mock; writes still denied");bool complete=false;SafeSD::Entry all[3];assert(SafeSD::list("/MEX68K/s19",all,3,0,true,&complete)==2&&complete);assert(SafeSD::list("/MEX68K/s19",all,2,0,true,&complete)==2&&!complete);assert(physicalWrites==0);puts("PASS RC13.2 EOF versus bounded listing, no writes");SafeSD::unmount();failMount=true;assert(!SafeSD::mount()&&!disk&&!SafeSD::mounted&&physicalWrites==0&&media==original);puts("PASS mount failure remains unmounted without format, repair or physical write");
 failMount=false;assert(SafeSD::mount());const char source[]="MOVEQ #1,D0\n";
 assert(!SafeSD::saveNewSource("/MEX68K/rom/NEW.ASM",source,strlen(source)));
 assert(!SafeSD::saveNewSource("/MEX68K/asm/../NEW.ASM",source,strlen(source)));
 assert(!SafeSD::saveNewSource("/MEX68K/asm/NEW.BAS",source,strlen(source)));
 assert(SafeSD::saveNewSource("/MEX68K/asm/NEW.ASM",source,strlen(source)));
 assert(physicalWrites==2&&files143["0:/MEX68K/asm/NEW.ASM"]==std::vector<uint8_t>(source,source+strlen(source))&&disk->status(0)==STA_PROTECT);
 assert(!SafeSD::saveNewSource("/MEX68K/asm/NEW.ASM",source,strlen(source))&&physicalWrites==2&&disk->status(0)==STA_PROTECT);
 assert(disk->write(0,bytes,0,1)==RES_WRPRT&&disk->ioctl(0,CTRL_TRIM,nullptr)==RES_WRPRT);
 puts("PASS RC9.1 scoped new-file SD save, overwrite and traversal denied, relock and no TRIM");
 failWrite=true;assert(!SafeSD::saveNewSource("/MEX68K/asm/FAIL.ASM",source,strlen(source))&&physicalWrites==2&&disk->status(0)==STA_PROTECT);
 puts("PASS RC9.1 SD simulated write failure relocks disk");
 failWrite=false;
 const char* source143="/MEX68K/tapes/ORIG.wav";
 auto& binary=files143["0:/MEX68K/tapes/ORIG.wav"];binary.resize(9001);for(size_t i=0;i<binary.size();++i)binary[i]=uint8_t(i*17);
 const auto snapshot=binary;std::array<uint8_t,FileOps143::Chunk*2> scratch{};size_t got=0;
 unsigned before=physicalWrites;
 assert(SafeSD::readChunk143(source143,9001,4096,scratch.data(),4096,got)&&got==4096&&!memcmp(scratch.data(),snapshot.data()+4096,got));
 assert(SafeSD::readChunk143(source143,9001,8192,scratch.data(),4096,got)&&got==809&&!memcmp(scratch.data(),snapshot.data()+8192,got));
 assert(!SafeSD::readChunk143(source143,9000,0,scratch.data(),4096,got)&&!SafeSD::readChunk143(source143,9001,9002,scratch.data(),4096,got));
 assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 puts("PASS RC14.3 binary chunk read: all bytes, end block, stale length, invalid offset, no writes");
 assert(!SafeSD::copy143(source143,"../evil.wav",9001,scratch.data()));
 assert(!SafeSD::copy143(source143,"orig.WAV",9001,scratch.data()));
 assert(!SafeSD::copy143("/MEX68K/basic/tbi12.bin","copy.bin",2966,scratch.data()));
 assert(!SafeSD::delete143("/MEX68K/rom/tutor13.bin","tutor13.bin",16384));
 assert(!SafeSD::delete143(source143,"WRONG.wav",9001));
 assert(!SafeSD::rename143(source143,"DEST.wav",9000));
 assert(physicalWrites==before);
 assert(SafeSD::copy143(source143,"COPY.wav",9001,scratch.data()));
 assert(files143["0:/MEX68K/tapes/COPY.wav"]==snapshot&&binary==snapshot&&disk->status(0)==STA_PROTECT);
 before=physicalWrites;assert(!SafeSD::copy143(source143,"COPY.wav",9001,scratch.data()));
 assert(!SafeSD::rename143(source143,"COPY.wav",9001));assert(physicalWrites==before);
 puts("PASS RC14.3 binary copy: 9001 bytes verified, source143 preserved, ROM/traversal/collision/stale size refused");
 badRead143=true;assert(!SafeSD::copy143(source143,"BAD.wav",9001,scratch.data()));badRead143=false;
 assert(!files143.count("0:/MEX68K/tapes/BAD.wav")&&files143.count("0:/MEX68K/tapes/BAD.wav.MEX28-PENDING")&&disk->status(0)==STA_PROTECT);
 failWrite=true;assert(!SafeSD::copy143(source143,"FAIL.wav",9001,scratch.data()));failWrite=false;
 assert(!files143.count("0:/MEX68K/tapes/FAIL.wav")&&files143.count("0:/MEX68K/tapes/FAIL.wav.MEX28-PENDING")&&disk->status(0)==STA_PROTECT);
 puts("PASS RC28 copy failure and corrupt readback: pending only, no automatic delete, write gate restored");
 assert(SafeSD::rename143("/MEX68K/tapes/COPY.wav","RENAMED.wav",9001));
 assert(!files143.count("0:/MEX68K/tapes/COPY.wav")&&files143["0:/MEX68K/tapes/RENAMED.wav"]==snapshot);
 assert(!SafeSD::delete143("/MEX68K/tapes/RENAMED.wav","renamed.wav",9001));
 assert(SafeSD::delete143("/MEX68K/tapes/RENAMED.wav","RENAMED.wav",9001));
 assert(!files143.count("0:/MEX68K/tapes/RENAMED.wav")&&binary==snapshot&&disk->status(0)==STA_PROTECT);
 assert(disk->ioctl(0,CTRL_TRIM,nullptr)==RES_WRPRT&&disk->write(0,bytes,0,1)==RES_WRPRT);
 puts("PASS RC14.3 explicit rename/delete, exact confirmation, original unchanged, TRIM and direct write refused");
 before=physicalWrites;
 assert(!SafeSD::mkdir26("/MEX68K/rom","BAD")&&!SafeSD::mkdir26("/","BAD")&&!SafeSD::mkdir26("/MEX68K/asm","..")&&physicalWrites==before);
 assert(SafeSD::mkdir26("/MEX68K/asm","PROJECT"));
 assert(!SafeSD::mkdir26("/MEX68K/asm","PROJECT")&&physicalWrites==before+1);
 assert(SafeSD::mkdir26("/MEX68K/asm/PROJECT","CHILD"));
 failWrite=true;assert(!SafeSD::mkdir26("/MEX68K/asm","FAIL"));failWrite=false;
 assert(disk->status(0)==STA_PROTECT&&disk->ioctl(0,CTRL_TRIM,nullptr)==RES_WRPRT);
 puts("PASS RC26 scoped directory creation, nested folder, collision, protected paths, injected failure and relock");

 assert(SafeSD::saveNewSource("/MEX68K/asm/PROJECT/NEW.ASM",source,strlen(source)));
 assert(files143["0:/MEX68K/asm/PROJECT/NEW.ASM"]==std::vector<uint8_t>(source,source+strlen(source)));
 before=physicalWrites;assert(!SafeSD::saveNewSource("/MEX68K/asm/PROJECT/NEW.ASM",source,strlen(source)));
 assert(!SafeSD::saveNewSource("/MEX68K/asm/MISSING/NEW.ASM",source,strlen(source)));
 assert(!SafeSD::saveNewSource("/MEX68K/asm/PROJECT/../NEW.ASM",source,strlen(source)));
 assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 puts("PASS RC26 nested new-source save: exact bytes, missing directory, collision, traversal refused");

 // Inject errors at every stage before publication; final name must not exist.
 const auto expected27=std::vector<uint8_t>(source,source+strlen(source));
 auto fault27=[&](const char* name,bool& fault,bool complete){
     std::string path=std::string("/MEX68K/asm/")+name;
     std::string key="0:"+path, pending=key+".MEX27-PENDING";
     fault=true;assert(!SafeSD::saveNewSource(path.c_str(),source,strlen(source)));fault=false;
     assert(!files143.count(key)&&files143.count(pending)&&disk->status(0)==STA_PROTECT);
     if(complete)assert(files143[pending]==expected27);
     const unsigned old=physicalWrites;
     SafeSD::unmount();assert(SafeSD::mount());
     assert(physicalWrites==old&&!SafeSD::saveNewSource(path.c_str(),source,strlen(source)));
     assert(physicalWrites==old&&disk->status(0)==STA_PROTECT);
 };
 fault27("SYNC.ASM",failSync27,true);
 fault27("CLOSE.ASM",failClose27,true);
 fault27("VERIFY.ASM",badStage27,true);
 fault27("RENAME.ASM",failRename27,true);
 fault27("WRITE.ASM",failWrite,false);
 puts("PASS RC27 staged source: injected write, sync, close, readback and rename failures; no final publication, no automatic recovery/write after remount");
 assert(!files143.count("0:/MEX68K/asm/NEW.ASM.MEX27-PENDING"));
 assert(files143["0:/MEX68K/asm/NEW.ASM"]==expected27);
 puts("PASS RC27 staged source successful publication and original collision protection");

 // RC28 binary staging fault injection, safe recovery, and mutual exclusion
 // between RC27 source and RC28 binary artifacts.
 auto fault28=[&](const char* name,bool& fault,bool complete){
     std::string key=std::string("0:/MEX68K/tapes/")+name;
     std::string pending=key+".MEX28-PENDING";
     fault=true;assert(!SafeSD::copy143(source143,name,9001,scratch.data()));fault=false;
     assert(!files143.count(key)&&files143.count(pending)&&disk->status(0)==STA_PROTECT);
     if(complete)assert(files143[pending]==snapshot);
     const unsigned old=physicalWrites;
     SafeSD::unmount();assert(SafeSD::mount());
     assert(physicalWrites==old&&!SafeSD::copy143(source143,name,9001,scratch.data()));
     assert(physicalWrites==old&&disk->status(0)==STA_PROTECT);
 };
 fault28("SYNC28.wav",failSync27,true);
 fault28("CLOSE28.wav",failClose27,true);
 fault28("VERIFY28.wav",badStage27,true);
 fault28("RENAME28.wav",failRename27,true);
 fault28("WRITE28.wav",failWrite,false);
 puts("PASS RC28 binary staging: all five injected faults, no final name, no boot recovery, write gate restored");
 before=physicalWrites;
 assert(!SafeSD::recoverCopy28(source143,"WRITE28.wav",9001,scratch.data()));
 files143["0:/MEX68K/tapes/VERIFY28.wav.MEX28-PENDING"][100]^=1;
 assert(!SafeSD::recoverCopy28(source143,"VERIFY28.wav",9001,scratch.data()));
 assert(!SafeSD::recoverCopy28(source143,"RENAME28.wav",9000,scratch.data()));
 assert(!SafeSD::recoverCopy28(source143,"MISSING28.wav",9001,scratch.data()));
 assert(physicalWrites==before);
 assert(SafeSD::recoverCopy28(source143,"RENAME28.wav",9001,scratch.data()));
 assert(files143["0:/MEX68K/tapes/RENAME28.wav"]==snapshot&&binary==snapshot);
 assert(!files143.count("0:/MEX68K/tapes/RENAME28.wav.MEX28-PENDING"));
 assert(!SafeSD::recoverCopy28(source143,"RENAME28.wav",9001,scratch.data()));
 assert(disk->status(0)==STA_PROTECT);
 puts("PASS RC28 explicit recovery: full comparison, rejects partial/corrupt/stale/missing/collision, original preserved");
 files143["0:/MEX68K/asm/CROSS.ASM.MEX28-PENDING"]={1};
 files143["0:/MEX68K/asm/OTHER.ASM.MEX27-PENDING"]={1};
 before=physicalWrites;
 assert(!SafeSD::saveNewSource("/MEX68K/asm/CROSS.ASM",source,strlen(source)));
 assert(!SafeSD::copy143("/MEX68K/asm/NEW.ASM","OTHER.ASM",strlen(source),scratch.data()));
 assert(physicalWrites==before);
 files143["0:/MEX68K/tapes/EMPTY.wav"]={};
 assert(SafeSD::copy143("/MEX68K/tapes/EMPTY.wav","EMPTYCOPY.wav",0,scratch.data()));
 assert(files143.count("0:/MEX68K/tapes/EMPTYCOPY.wav")&&files143["0:/MEX68K/tapes/EMPTYCOPY.wav"].empty());
 puts("PASS RC28 RC27/RC28 pending collision and zero-byte copy");

 before=physicalWrites;
 assert(!SafeSD::recoverSource28("/MEX68K/asm/WRITE.ASM",source,strlen(source)));
 assert(!SafeSD::recoverSource28("/MEX68K/asm/RENAME.ASM","WRONG",5));
 assert(!SafeSD::recoverSource28("/MEX68K/asm/CROSS.ASM",source,strlen(source)));
 assert(!SafeSD::recoverSource28("/MEX68K/rom/TUTOR.ASM",source,strlen(source)));
 assert(physicalWrites==before);
 assert(SafeSD::recoverSource28("/MEX68K/asm/RENAME.ASM",source,strlen(source)));
 assert(files143["0:/MEX68K/asm/RENAME.ASM"]==expected27);
 assert(!files143.count("0:/MEX68K/asm/RENAME.ASM.MEX27-PENDING"));
 assert(!SafeSD::recoverSource28("/MEX68K/asm/RENAME.ASM",source,strlen(source)));
 assert(disk->status(0)==STA_PROTECT);
 puts("PASS RC28 source recovery: exact draft, partial/changed/protected/collision refusal and relock");

 folders26.insert("0:/MEX68K/tapes/basic");
 const char* tape="10 PRINT 5\n";
 assert(SafeSD::saveNewSource("/MEX68K/tapes/basic/DEMO.BAS",tape,strlen(tape)));
 char tapeRead[64];size_t tapeN=0;
 assert(SafeSD::readText("/MEX68K/tapes/basic/DEMO.BAS",tapeRead,sizeof tapeRead,tapeN)&&tapeN==strlen(tape)&&!strcmp(tapeRead,tape));
 before=physicalWrites;
 assert(!SafeSD::saveNewSource("/MEX68K/tapes/basic/DEMO.BAS",tape,strlen(tape)));
 assert(!SafeSD::saveNewSource("/MEX68K/tapes/basic2/DEMO.BAS",tape,strlen(tape)));
 assert(!SafeSD::saveNewSource("/OTHER/DEMO.BAS",tape,strlen(tape)));
 assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 puts("PASS RC37 real driver SD source cassette create/readback/collision/scope/relock");

 char leaf46[112],record46[256],path46[160],read46[256];size_t n46=0;
 const size_t len46=Cassette46::pack(record46,sizeof record46,Cassette46::Type::Basic,0,"DEMO.BAS",tape,strlen(tape));
 assert(len46&&Cassette46::makeLeaf(leaf46,sizeof leaf46,1,1,1,0,Cassette46::duration(strlen(tape)),Cassette46::Type::Basic,"DEMO.BAS"));
 snprintf(path46,sizeof path46,"/MEX68K/tapes/%s",leaf46);
 assert(SafeSD::saveNewSource(path46,record46,len46));assert(SafeSD::readText(path46,read46,sizeof read46,n46)&&n46==len46&&!memcmp(read46,record46,len46));
 before=physicalWrites;assert(!SafeSD::saveNewSource(path46,record46,len46));record46[len46-1]^=1;
 assert(!SafeSD::saveNewSource(path46,record46,len46));assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 assert(SafeSD::saveNewSource("/MEX68K/tapes/K46L01_0001.TXT","TAPE ONE",8));
 assert(SafeSD::saveNewSource("/MEX68K/tapes/K46P01_0001.TXT","LOCK",4));
 assert(!SafeSD::saveNewSource("/MEX68K/tapes/K46P01_0001.TXT","UNLOCK",6));
 assert(!SafeSD::saveNewSource("/MEX68K/tapes/K46P01_0002.TXT","INVALID",7));
 assert(SafeSD::saveNewSource("/MEX68K/tapes/K46P01_0002.TXT","UNLOCK",6));
 puts("PASS RC46 SD immutable K7, CRC, readback, duplicate refusal, label, relock (mock FAT)");
 char session59[13];const uint8_t jpeg59[]={255,216,10,20,255,217};
 assert(SafeSD::captureStart59(session59,sizeof session59)&&!strcmp(session59,"SESSION_0001"));
 assert(SafeSD::captureStart59(session59,sizeof session59)&&!strcmp(session59,"SESSION_0002"));
 const char* cap59="/MEX68K/CAPTURES/SESSION_0001/0001_ASM.jpg";
 const char* capB59="/MEX68K/CAPTURES/SESSION_0001/0002_DEBUG.jpg";
 assert(SafeSD::captureSave59(cap59,jpeg59,sizeof jpeg59));assert(SafeSD::captureSave59(capB59,jpeg59,sizeof jpeg59));
 uint64_t size59=0;assert(SafeSD::captureInfo59(cap59,size59)&&size59==sizeof jpeg59);
 assert(files143[std::string("0:")+cap59]==std::vector<uint8_t>(jpeg59,jpeg59+sizeof jpeg59));
 before=physicalWrites;assert(!SafeSD::captureSave59(cap59,jpeg59,sizeof jpeg59));assert(!SafeSD::captureSave59("/MEX68K/asm/0001_ASM.jpg",jpeg59,sizeof jpeg59));assert(!SafeSD::captureSave59("/MEX68K/CAPTURES/SESSION_0001/../0003_ASM.jpg",jpeg59,sizeof jpeg59));assert(!SafeSD::captureSave59("/MEX68K/CAPTURES/SESSION_0001/0003_ASM.jpg",jpeg59+1,sizeof jpeg59-1));assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 puts("PASS RC59 actual scoped SD code on fake FAT: separate sessions, verified staging, duplicate/traversal/non-JPEG refusal");
 assert(!SafeSD::captureDelete59(cap59,sizeof jpeg59+1));assert(!SafeSD::captureDelete59("/MEX68K/asm/NEW.ASM",strlen(source)));assert(!SafeSD::delete143(cap59,"0001_ASM.jpg",sizeof jpeg59));
 assert(SafeSD::captureDelete59(cap59,sizeof jpeg59));assert(!SafeSD::captureInfo59(cap59,size59));assert(SafeSD::captureInfo59(capB59,size59));assert(files143.count("0:/MEX68K/asm/NEW.ASM")&&disk->status(0)==STA_PROTECT);
 puts("PASS RC59 deletion isolates selected capture, checks size, preserves other images and source; generic mutation still denied");

 // R2: reproduce FAT long-name refusal without bypassing write protections.
 failSessionMkdir59=true;assert(!SafeSD::captureStart59(session59,sizeof session59));assert(!session59[0]&&strstr(SafeSD::captureError59(),"Create session")&&disk->status(0)==STA_PROTECT);failSessionMkdir59=false;
 puts("PASS RC59 R2 failed mkdir reports exact phase and FAT code, gate reclosed");
 shortFat59=true;folders26.insert("0:/MEX68K/CAPTURES/S0001");folders26.insert("0:/MEX68K/CAPTURES/S0002");
 assert(SafeSD::captureStart59(session59,sizeof session59)&&!strcmp(session59,"S0003"));
 char shortPath[100];assert(Capture59::imagePath(shortPath,sizeof shortPath,session59,1,"DEBUG_REGISTRES_DIALOG"));assert(!strcmp(shortPath,"/MEX68K/CAPTURES/S0003/0001_DBG.JPG"));
 assert(SafeSD::captureSave59(shortPath,jpeg59,sizeof jpeg59));assert(SafeSD::captureInfo59(shortPath,size59)&&size59==sizeof jpeg59);
 assert(!SafeSD::captureSave59(shortPath,jpeg59,sizeof jpeg59));assert(SafeSD::captureDelete59(shortPath,sizeof jpeg59));assert(!SafeSD::captureInfo59(shortPath,size59));assert(disk->status(0)==STA_PROTECT);
 assert(!Capture59::path("/MEX68K/CAPTURES/S0003/../0001_DBG.JPG"));shortFat59=false;
 puts("PASS RC59 R2 short FAT names, verified JPEG staging, no overwrite, selective deletion");
 // R3: reproduce FAT1 during folder lookup, including actual disk callback failures.
 probeCaptureStat59=true;failPhysicalRead59=1;failedPhysicalReads59=0;
 assert(SafeSD::captureStart59(session59,sizeof session59)&&failedPhysicalReads59==1);
 assert(SafeSD::captureCheckSession59(session59)&&disk->status(0)==STA_PROTECT);
 puts("PASS RC59 R3 transient physical SD read failure recovered, write gate restored");
 failStat59=1;assert(SafeSD::captureStart59(session59,sizeof session59)&&failStat59==0);
 puts("PASS RC59 R3 one metadata read retry recovers transient FAT1");
 before=physicalWrites;failPhysicalRead59=100;failedPhysicalReads59=0;
 assert(!SafeSD::captureStart59(session59,sizeof session59)&&!session59[0]);
 assert(strstr(SafeSD::captureError59(),"Read folder (FAT 1)")&&failedPhysicalReads59==6);
 assert(physicalWrites==before&&disk->status(0)==STA_PROTECT);
 failPhysicalRead59=0;probeCaptureStat59=false;
 puts("PASS RC59 R3 persistent FAT1 bounded to six raw attempts, no write, no session published");

 failPhysicalRead59=1;failedPhysicalReads59=0;
 assert(disk->read(0,bytes,0,1)==RES_ERROR&&failedPhysicalReads59==1);
 puts("PASS RC59 R3 retry scope does not change ordinary SD read behavior");

 if(argc>1&&strcmp(argv[1],"--rename-fault")==0){
     failRename27=true;assert(!SafeSD::captureSave59(cap59,jpeg59,sizeof jpeg59));failRename27=false;
     assert(files143.count(std::string("0:")+cap59+".PENDING")&&!files143.count(std::string("0:")+cap59));
     assert(!SafeSD::captureDelete59((std::string(cap59)+".PENDING").c_str(),sizeof jpeg59));
     assert(disk->status(0)==STA_PROTECT&&SafeSD::captureWriteLocked59());
     puts("PASS RC59 R4 interrupted publication retains pending artifact and quarantines volume");return 0;
 }
 if(argc>1&&strcmp(argv[1],"--mkdir-fault")==0){
     failPhysicalWrite59=true;const unsigned attempts=writeAttempts59;
     assert(!SafeSD::captureStart59(session59,sizeof session59)&&!session59[0]);
     assert(writeAttempts59==attempts+1&&physicalWrites==before&&disk->status(0)==STA_PROTECT&&SafeSD::captureWriteLocked59());
     puts("PASS RC59 R4 failed physical mkdir write is never retried; gate remains protected");return 0;
 }
 // Reproduce the fifth capture: earlier file intact, CRC-style raw write
 // fault on second physical sector of a larger JPEG, dirty FAT window.
 std::vector<uint8_t> large(4096,42);large[0]=255;large[1]=216;large[large.size()-2]=255;large.back()=217;
 const char* good="/MEX68K/CAPTURES/SESSION_0001/0003_DEBUG.jpg";
 const char* bad="/MEX68K/CAPTURES/SESSION_0001/0004_DEBUG_VUE.jpg";
 physicalCapture59=true;
 assert(SafeSD::captureSave59(good,large.data(),large.size()));assert(maxWriteChunk59==1);
 puts("PASS RC59 R4 large JPEG write split into single physical sectors and verified");
 const auto epochBefore=SafeSD::captureEpoch59();const auto detachBefore=detachCount59;
 const auto syncBefore=writeSync59,closeBefore=writeClose59;const auto attempts=writeAttempts59;
 failWriteAt59=attempts+2;
 if(argc>1&&strcmp(argv[1],"--remount-fault")==0){
     failMount=true;assert(!SafeSD::captureSave59(bad,large.data(),large.size()));
     assert(!SafeSD::mounted&&SafeSD::captureWriteLocked59()&&writeAttempts59==attempts+2&&detachCount59==detachBefore+1);
     assert(!SafeSD::captureInfo59(good,size59)&&!SafeSD::captureSave59(bad,large.data(),large.size()));
     assert(writeAttempts59==attempts+2);
     puts("PASS RC59 R4 failed read-only remount stays offline and never retries writes");return 0;
 }
 assert(!SafeSD::captureSave59(bad,large.data(),large.size()));
 assert(writeAttempts59==attempts+2&&writeSync59==syncBefore&&writeClose59==closeBefore);
 assert(detachCount59==detachBefore+1&&!dirtyWindow59&&SafeSD::captureEpoch59()!=epochBefore&&SafeSD::mounted&&SafeSD::captureWriteLocked59());
 assert(!files143.count(std::string("0:")+bad)&&files143.count(std::string("0:")+bad+".PENDING"));
 puts("PASS RC59 R4 CRC-like write failure stops before sync/close, detaches dirty FAT, remounts read-only");
 const auto noWrites=writeAttempts59;
 SafeSD::Entry rows[8];unsigned count=0;bool completeR4=false;
 assert(SafeSD::captureList59("/MEX68K/CAPTURES/SESSION_0001",rows,8,0,count,completeR4)&&completeR4&&count>=2);
 assert(SafeSD::captureInfo59(good,size59)&&size59==large.size());
 FIL readback={};assert(SafeSD::openRead(readback,good));std::vector<uint8_t> recovered(large.size());UINT recoveredBytes=0;assert(f_read(&readback,recovered.data(),recovered.size(),&recoveredBytes)==FR_OK&&recoveredBytes==large.size()&&recovered==large);assert(f_close(&readback)==FR_OK);
 assert(SafeSD::captureInfo59(capB59,size59)&&size59==sizeof jpeg59);
 assert(!SafeSD::captureStart59(session59,sizeof session59)&&!SafeSD::captureDelete59(good,large.size())&&!SafeSD::saveNewSource("/MEX68K/asm/QUAR.ASM",source,strlen(source)));
 assert(writeAttempts59==noWrites&&disk->status(0)==STA_PROTECT);
 puts("PASS RC59 R4 catalogue and previous JPEG recover after failure; all SD mutations refused until reboot");
 physicalCapture59=false;
 const auto epoch=SafeSD::captureEpoch59();SafeSD::unmount();assert(SafeSD::captureEpoch59()!=epoch&&!SafeSD::captureSave59(cap59,jpeg59,sizeof jpeg59));
 puts("PASS RC59 unmount invalidates capture epoch; missing SD fails closed");
 assert(SafeSD::mount()&&SafeSD::captureWriteLocked59()&&!SafeSD::captureStart59(session59,sizeof session59));
 assert(!SafeSD::captureDelete59(good,large.size())&&writeAttempts59==noWrites&&disk->status(0)==STA_PROTECT);
 puts("PASS RC59 R4 explicit SD remount does not clear write quarantine");
}

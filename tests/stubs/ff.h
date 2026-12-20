#pragma once
#include <stdint.h>
#include <stddef.h>
using BYTE=uint8_t;using WORD=uint16_t;using DWORD=uint32_t;using UINT=unsigned;using FSIZE_t=uint32_t;
struct FATFS{unsigned csize=8;};struct FIL{FSIZE_t length=0,pos=0;char path[520]{};};struct FF_DIR{int n=0;};struct FILINFO{char fname[256];unsigned fattrib;FSIZE_t fsize;};
enum FRESULT{FR_OK,FR_DISK_ERR,FR_WRITE_PROTECTED,FR_NO_FILE,FR_NO_PATH,FR_INVALID_NAME,FR_EXIST};
#define AM_DIR 16
#define AM_RDO 1
#define AM_HID 2
#define AM_SYS 4
#define FA_READ 1
#define FA_OPEN_EXISTING 0
#define f_size(f) ((f)->length)
FRESULT f_mount(FATFS*,const char*,BYTE);FRESULT f_opendir(FF_DIR*,const char*);FRESULT f_closedir(FF_DIR*);FRESULT f_readdir(FF_DIR*,FILINFO*);FRESULT f_open(FIL*,const char*,BYTE);FRESULT f_close(FIL*);FRESULT f_read(FIL*,void*,UINT,UINT*);FRESULT f_lseek(FIL*,FSIZE_t);FRESULT f_getfree(const char*,DWORD*,FATFS**);

#define FA_WRITE 2
#define FA_CREATE_NEW 4
FRESULT f_stat(const char*,FILINFO*);FRESULT f_write(FIL*,const void*,UINT,UINT*);FRESULT f_sync(FIL*);FRESULT f_rename(const char*,const char*);

FRESULT f_unlink(const char*);

FRESULT f_mkdir(const char*);

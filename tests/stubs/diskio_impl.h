#pragma once
#include "ff.h"
using DSTATUS=BYTE;enum DRESULT{RES_OK,RES_ERROR,RES_WRPRT,RES_NOTRDY,RES_PARERR};
#define STA_PROTECT 4
#define STA_NOINIT 1
#define CTRL_SYNC 0
#define GET_SECTOR_COUNT 1
#define GET_SECTOR_SIZE 2
#define GET_BLOCK_SIZE 3
#define CTRL_TRIM 4
struct ff_diskio_impl_t{DSTATUS(*init)(BYTE);DSTATUS(*status)(BYTE);DRESULT(*read)(BYTE,BYTE*,DWORD,UINT);DRESULT(*write)(BYTE,const BYTE*,DWORD,UINT);DRESULT(*ioctl)(BYTE,BYTE,void*);};
void ff_diskio_register(BYTE,const ff_diskio_impl_t*);int ff_diskio_get_drive(BYTE*);
#define ff_diskio_unregister(p) ff_diskio_register(p,nullptr)

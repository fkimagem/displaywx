#pragma once
#include <stdint.h>
#define FF_VOLUMES 2
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef unsigned UINT;
typedef int FRESULT;
typedef struct { int dummy; } FATFS;
#define FR_OK 0
FRESULT f_mount(FATFS *, const char *, BYTE);

#pragma once
#include "diskio.h"
#include "esp_system.h"
typedef struct {
    DSTATUS (*init)(BYTE);
    DSTATUS (*status)(BYTE);
    DRESULT (*read)(BYTE, BYTE *, DWORD, UINT);
    DRESULT (*write)(BYTE, const BYTE *, DWORD, UINT);
    DRESULT (*ioctl)(BYTE, BYTE, void *);
} ff_diskio_impl_t;
esp_err_t ff_diskio_get_drive(BYTE *);
void ff_diskio_register(BYTE, const ff_diskio_impl_t *);

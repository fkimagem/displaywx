#pragma once
#include "esp_system.h"
#include "ff.h"
esp_err_t esp_vfs_fat_register(const char *, const char *, unsigned, FATFS **);
esp_err_t esp_vfs_fat_unregister_path(const char *);

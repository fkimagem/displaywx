#pragma once
#include <mutex>
using SemaphoreHandle_t=std::mutex*;
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return new std::mutex;}
inline int xSemaphoreTake(SemaphoreHandle_t s,unsigned){s->lock();return 1;}
inline void xSemaphoreGive(SemaphoreHandle_t s){s->unlock();}
inline void vSemaphoreDelete(SemaphoreHandle_t s){delete s;}

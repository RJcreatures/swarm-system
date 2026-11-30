#pragma once
#include <stddef.h>
typedef void* QueueHandle_t; static QueueHandle_t xQueueCreate(size_t,size_t){return reinterpret_cast<void*>(1);}static int xQueueSend(QueueHandle_t,const void*,int){return 1;}static int xQueueReceive(QueueHandle_t,void*,int){return 0;}

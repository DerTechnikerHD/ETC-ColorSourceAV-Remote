#pragma once
// Tasks laufen im Browser abwechselnd: vTaskDelay() gibt an den nächsten ab (siehe web/runtime.cpp).
#include <cstddef>
#include <cstdint>
typedef int BaseType_t;
typedef void* TaskHandle_t;
typedef struct QueueShim* QueueHandle_t;
typedef void* SemaphoreHandle_t;
enum { pdFALSE = 0, pdTRUE = 1, pdPASS = 1 };
#define pdMS_TO_TICKS(ms) (ms)

BaseType_t xTaskCreate(void (*fn)(void*), const char*, uint32_t, void* arg, int, TaskHandle_t*);
inline BaseType_t xTaskCreatePinnedToCore(void (*fn)(void*), const char* n, uint32_t s, void* arg, int p, TaskHandle_t* h, int) {
    return xTaskCreate(fn, n, s, arg, p, h);
}
void vTaskDelay(uint32_t ms);
void vTaskDelete(TaskHandle_t);

QueueHandle_t xQueueCreate(size_t depth, size_t itemSize);
BaseType_t xQueueSend(QueueHandle_t, const void* item, uint32_t);
BaseType_t xQueueReceive(QueueHandle_t, void* item, uint32_t);

// Es läuft immer nur ein Task, Sperren sind überflüssig
inline SemaphoreHandle_t xSemaphoreCreateMutex() { static int m; return &m; }
inline BaseType_t xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return pdTRUE; }
inline BaseType_t xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }

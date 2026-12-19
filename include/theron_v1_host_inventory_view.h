#ifndef THERON_V1_HOST_INVENTORY_VIEW_H
#define THERON_V1_HOST_INVENTORY_VIEW_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint8_t mode, aux, x, y, table[20];
    bool valid;
} TheronV1HostInventoryView;
#endif

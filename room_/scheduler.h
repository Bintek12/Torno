#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

void scheduler_init(void);
void scheduler_tick(uint32_t now);

#endif
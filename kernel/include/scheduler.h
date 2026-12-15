#ifndef FCHICKEN_SCHEDULER_H
#define FCHICKEN_SCHEDULER_H
#include <stdint.h>
void scheduler_init(void);
_Noreturn void scheduler_start(void);
void scheduler_yield(void);
uint64_t scheduler_switches(void);
#endif

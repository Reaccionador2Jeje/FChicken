#include <stdint.h>
#include "scheduler.h"
#include "serial.h"
#include "arch.h"

#define TASK_COUNT 2
#define TASK_STACK_SIZE 4096

typedef struct {
    uint64_t *stack_pointer;
    uint8_t stack[TASK_STACK_SIZE] __attribute__((aligned(16)));
    void (*entry)(void);
} task_t;

extern void arch_context_switch(uint64_t **old_rsp, uint64_t *new_rsp);
static task_t tasks[TASK_COUNT];
static uint64_t *bootstrap_stack;
static int current_task = -1;
static uint64_t switches;

static void task_bootstrap(void) {
    tasks[current_task].entry();
    for (;;) scheduler_yield();
}

static void task_one(void) {
    serial_write("[TASK 1] Cooperative task is running.\\n");
    while (timer_ticks() == 0) scheduler_yield();
    serial_write("[TIMER] PIT interrupt received.\\n");
    for (;;) scheduler_yield();
}
static void task_two(void) {
    serial_write("[TASK 2] Round-robin task is running.\n");
    for (;;) scheduler_yield();
}

static void task_create(unsigned index, void (*entry)(void)) {
    uint64_t *sp = (uint64_t *)(tasks[index].stack + TASK_STACK_SIZE - 8);
    tasks[index].entry = entry;
    *--sp = (uint64_t)task_bootstrap;
    *--sp = 0; /* rbp */
    *--sp = 0; /* rbx */
    *--sp = 0; /* r12 */
    *--sp = 0; /* r13 */
    *--sp = 0; /* r14 */
    *--sp = 0; /* r15 */
    tasks[index].stack_pointer = sp;
}

void scheduler_init(void) {
    current_task = -1;
    switches = 0;
    task_create(0, task_one);
    task_create(1, task_two);
}

_Noreturn void scheduler_start(void) {
    current_task = 0;
    ++switches;
    arch_context_switch(&bootstrap_stack, tasks[0].stack_pointer);
    for (;;) __asm__ volatile ("hlt");
}

void scheduler_yield(void) {
    int previous = current_task;
    current_task = (current_task + 1) % TASK_COUNT;
    ++switches;
    arch_context_switch(&tasks[previous].stack_pointer, tasks[current_task].stack_pointer);
}

uint64_t scheduler_switches(void) { return switches; }

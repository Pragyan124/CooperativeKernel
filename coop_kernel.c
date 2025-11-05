#include <windows.h>
#include <stdio.h>

#define MAX_TASKS 8

typedef void (*task_func)(void);

typedef struct {
    LPVOID fiber;
    int active;
} Task;

static Task tasks[MAX_TASKS];
static int current_task = -1;
static int total_tasks = 0;
static LPVOID main_fiber = NULL;

// Forward declarations
void yield();
void end_task();

// Switch to next active fiber
void schedule() {
    int next = (current_task + 1) % total_tasks;
    for (int i = 0; i < total_tasks; i++) {
        int idx = (next + i) % total_tasks;
        if (tasks[idx].active) {
            current_task = idx;
            SwitchToFiber(tasks[idx].fiber);
            return;
        }
    }
    // No active tasks left, return to main
    SwitchToFiber(main_fiber);
}

// Task voluntarily yields control
void yield() {
    schedule();
}

// End the current task
void end_task() {
    printf("Task %d finished.\n", current_task);
    tasks[current_task].active = 0;
    yield();
}

// Task wrapper (so user function can call end_task)
void __stdcall task_wrapper(void *param) {
    task_func func = (task_func)param;
    func();
    end_task();
}

// Create a new cooperative task
void create_task(task_func func) {
    if (total_tasks >= MAX_TASKS) {
        printf("Max tasks reached!\n");
        return;
    }
    tasks[total_tasks].fiber = CreateFiber(0, task_wrapper, func);
    tasks[total_tasks].active = 1;
    total_tasks++;
}

// Example tasks
void task1() {
    for (int i = 0; i < 5; i++) {
        printf("[Task1] step %d\n", i);
        Sleep(300);
        yield();
    }
}

void task2() {
    for (int i = 0; i < 5; i++) {
        printf("[Task2] step %d\n", i);
        Sleep(500);
        yield();
    }
}

int main() {
    // Convert main thread to a fiber so we can switch back to it
    main_fiber = ConvertThreadToFiber(NULL);

    create_task(task1);
    create_task(task2);

    printf("Starting scheduler...\n");
    schedule();

    printf("All tasks finished.\n");

    // Clean up
    for (int i = 0; i < total_tasks; i++) {
        if (tasks[i].fiber)
            DeleteFiber(tasks[i].fiber);
    }

    // Convert back to thread (optional cleanup)
    ConvertFiberToThread();
    return 0;
}

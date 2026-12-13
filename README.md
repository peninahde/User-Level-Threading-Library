# User-Level Threading Library & Round-Robin Scheduler (C)



A lightweight user-level threading framework built entirely in C, featuring custom context switching and a preemptive scheduling algorithm.



## Features

- **User-Level Context Switching:** Utilizes `sigsetjmp` and `siglongjmp` to manually save and restore thread execution states.

- **Preemptive Round-Robin Scheduler:** Driven by a virtual timer combined with POSIX signal masking (`sigprocmask`) to manage time slices.

- **Strict Resource Constraints:** Enforces static memory management frameworks tailored to mirror embedded and RTOS environment limitations.



## Core Files

- `uthreads.c` - Core implementation of the user-level thread management and scheduling logic.

- `queue.c` / `queue.h` - Internal tracking and queue management structures for thread states.



## Usage

Include the library header in your low-level C applications to manage cooperative or preemptive user-space tasks independently of kernel thread pools.

## Authors
Built as a two-person project by Peninah Deichman and Avi Grad.
- **Peninah:** library setup (`uthread_init`), the Round-Robin scheduler (`schedule_next`), sleep and resume, quantum counting, the example program and the scheduler tests.
- **Avi:** spawning, terminating and blocking threads, the context switch and signal masking, the ready queue (`queue.c`) and its tests.

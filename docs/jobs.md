# Phase 1.1 job lifecycle
Single-threaded in-memory manager with bounded record capacity and monotonic process-local IDs. Created jobs can start or be removed; running jobs can finish successfully or fail; terminal jobs can be removed but not restarted. Running jobs cannot be removed. The CLI demo runs one embedded trusted probe synchronously. No network, persistence, concurrency, cancellation, OS isolation or arbitrary script input is supported. IDs are not authentication tokens. Capacity counts all retained records.

## Phase 1.3
Running jobs own independent persistent RuntimeSession instances. Globals persist between trusted calls within a job; each call resets its interrupt budget. Errors retire the job and close its VM. Finish closes the VM and checks allocator cleanup. Still single-threaded, trusted-only, and not process isolation.

## Phase 1.4
The scheduler borrows a JobManager that must outlive it. It owns a bounded FIFO queue of trusted source strings (maximum 4096 bytes each, no embedded NUL). Dispatch executes one task synchronously. Tasks for retired jobs return an empty result and do not block later tasks. No parallelism, preemption, timers, or external submission is supported.

## Phase 1.5
Scheduler cancel(id) removes all queued tasks for that job, preserving other tasks' FIFO order. Shutdown discards pending work, closes admission, closes running VMs, and marks unstarted jobs stopped. Terminal records remain available for inspection/removal. Repeated shutdown returns the original cleanup outcome. Call scheduler shutdown between dispatches; it does not interrupt executing code or handle OS signals. Direct manager shutdown also prevents scheduler dispatch/admission; call scheduler shutdown to discard its remaining queue.

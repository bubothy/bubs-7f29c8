# Phase 1.1 job lifecycle
Single-threaded in-memory manager with bounded record capacity and monotonic process-local IDs. Created jobs can start or be removed; running jobs can finish successfully or fail; terminal jobs can be removed but not restarted. Running jobs cannot be removed. The CLI demo runs one embedded trusted probe synchronously. No network, persistence, concurrency, cancellation, OS isolation or arbitrary script input is supported. IDs are not authentication tokens. Capacity counts all retained records.

## Phase 1.3
Running jobs own independent persistent RuntimeSession instances. Globals persist between trusted calls within a job; each call resets its interrupt budget. Errors retire the job and close its VM. Finish closes the VM and checks allocator cleanup. Still single-threaded, trusted-only, and not process isolation.

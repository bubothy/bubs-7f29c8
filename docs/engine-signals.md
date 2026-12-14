# Engine signal foundation

Phase 4.2 introduces a native single-threaded bounded signal with monotonic connection IDs, ordered synchronous dispatch, disconnection, and explicit close. Connections added during dispatch run on the next emission; disconnected callbacks are skipped. Nested emission is rejected. Callback exceptions propagate and reset dispatch state. The owner must outlive dispatch. This is not yet a Luau binding, asynchronous scheduler, or RunService event implementation.

Phase 4.2b adds an experimental VM-local Signal.new() library, implemented in embedded Luau so callback references are managed by the VM. Connect, Disconnect, IsConnected, Fire and Destroy are supported. It is separate from the native dispatcher; no engine events are wired yet. Dispatch is synchronous, numeric-only, and capped at 128 active connections per signal. Trusted scripts only; yielding callbacks and adversarial workloads are not supported.

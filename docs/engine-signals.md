# Engine signal foundation

Phase 4.2 introduces a native single-threaded bounded signal with monotonic connection IDs, ordered synchronous dispatch, disconnection, and explicit close. Connections added during dispatch run on the next emission; disconnected callbacks are skipped. Nested emission is rejected. Callback exceptions propagate and reset dispatch state. The owner must outlive dispatch. This is not yet a Luau binding, asynchronous scheduler, or RunService event implementation.

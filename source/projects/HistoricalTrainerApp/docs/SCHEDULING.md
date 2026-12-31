# M2 — Scheduling

Count unit: nine contracts below — **5 EXACT (nominal values/order), 3 APPROXIMATED, 1 UNRESOLVED**. EXACT never means measured real-time equivalence with the original CLR/game.

`Scheduler.h/.cpp` supplies a deadline queue and asynchronous scan workers. `AppController` resumes core callbacks on the UI pump; the same queue accepts a virtual clock in tests. The historical core and its callback bodies are unchanged.

| Contract | Classification | Implemented behavior | Limits / divergence |
|---|---|---|---|
| 250-ms pulse | EXACT | The unchanged Laps handler requests 250; scheduler deadline is request-time +250. Mock tests prove no early write and the +0x2C update-window interaction. | Exact nominal value/order; not exact physical elapsed time. |
| 500-ms operations | EXACT | Timer, acceleration, brake and jump handlers retain their 500-ms requests. Virtual-clock tests check the boundary. | No replacement with blocking Sleep in an option handler. |
| 500/1000-ms update requests | EXACT | Core selects 500 detached / 1000 attached; adapter queues those values. | Invalid-number recovery uses an additional documented retry; scans can defer the update. |
| Delayed values and live T reload | EXACT | Unchanged callbacks write historical second values and read the current T slot after the wait. Decrease writes 2 again. | The safe session layer cancels these callbacks at shutdown; reference mock mode retains them. |
| Post-initialization continuation order | EXACT | Scan completion enters the existing continuation; prerequisite order and handler-after-initialization order are unchanged. | Execution thread/queue latency is an integration implementation, below. |
| Toggle and concurrent initialization timing | APPROXIMATED | UI/core mutations run on the UI thread. A second action is declined while a scan is in progress; update callbacks are deferred in 15-ms increments during scans. | Avoids shared-slot initialization races without editing core code; does not claim CLR reentrancy equivalence. |
| Shutdown and cancellation | APPROXIMATED | Safe app cancels queued callbacks, requests scan cancellation, joins workers, then invokes core shutdown and any journal recovery. | Historical core has no equivalent cancellation. Already-issued memory operations cannot be undone by cancelling a queue. |
| Scheduler / worker implementation | APPROXIMATED | Win32 timer polls the queue every nominal 15 ms; GetTickCount64 deadlines; up to four region workers; future completion is delivered through the UI pump. | Replaces .NET task/synchronization-context machinery. Equal deadlines use insertion order in this implementation. |
| Physical latency and game consumption | UNRESOLVED | OS scheduling, message-pump delays, game hook execution, command coalescing/double-consumption, floating comparison outcome and object lifetime are not observed. | No runtime game verification; nominal 500 ms does not prove an exact real-time interval or two game modifications. |

The reference `Behavior::Historical` mode is used by tests to retain historical delayed writes after `TClose`. The shipped UI always selects `Behavior::SafeIntegration`; it does not offer a switch that disables the journal/failure protections. Reference-mode mock tests demonstrate the Decrease write 2 after shutdown, timer option interference, and live T-slot reloading. This mode retains selected historical port behaviors; it is not a complete CLR emulator, and its numeric/scheduler adapters remain compatibility implementations. Safe-mode tests demonstrate cancellation and worker joining before restoration.

Laps retains a 250-ms pulse against an approximately 1000-ms editor loop. Its initializer writes at +0x2B; a callback does not repair that mismatch. A mock pulse that misses the update leaves the consumed field zero; one overlapping an update writes the live editor at +0x2C. These are simulated timing cases, not game observations.

When a scan is cancelled, the adapter checks cancellation at query/read/worker boundaries and waits for in-flight workers to finish before releasing their referenced objects. It cannot interrupt a Windows API call already in progress; shutdown can therefore take longer than one UI timer interval. Worker results from an old generation are discarded. The core restore-site order is preserved regardless of this cancellation policy.

Any invalid-number exception in an update is caught outside the core and schedules a retry. Other failures cancel pending work and initiate journal-backed cleanup. A failure to restore keeps the session/journal available for Disconnect retry. C++ exception delivery is not asserted to reproduce NativeAOT task-fault semantics.

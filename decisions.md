# Decisions (Architecture Decision Records)

Significant decisions with lasting consequences, newest last. Format:
context → decision → consequences → status. Verified against the code and CI
history before recording.

---

## ADR-CHAT-1: Blocking I/O with thread-per-connection (the pattern is the subject)

- **Status:** Accepted (initial design; reaffirmed 2026-12-19)
- **Context:** Boost.Asio supports async (`io_context` + handlers) and
  blocking styles; async scales to tens of thousands of connections but
  inverts the code's structure.
- **Decision:** Blocking accept loop + one detached session thread per client
  + a mutex-guarded registry. The C10K ceiling is documented as the model's
  known boundary, not a defect to engineer away.
- **Consequences:** (+) The server reads like the textbook diagram; each
  concern (accept, session, broadcast) is a small function. (−) One stalled
  peer can delay the broadcast (sync writes under a mutex); memory grows
  ~1 stack per client; graceful shutdown needs care. Mitigations stay within
  the model (write timeout, size cap — [roadmap.md](roadmap.md) §2–3); an
  async rewrite is a plan revision.
- **Related:** [spec-engine.md](spec-engine.md) §2/§5; [research-log.md](research-log.md) R2.

## ADR-CHAT-2: Pointer registry with session-owned lifetime

- **Status:** Accepted (v1.1.0 — replacing the never-populated map)
- **Context:** Broadcast needs to reach all sockets; sockets live on session
  threads' stacks.
- **Decision:** `unordered_set<tcp::socket*>`; the session inserts on start
  and erases before its frame dies (all paths); broadcast dereferences
  pointers under the mutex; failed writers are erased in the same pass.
- **Consequences:** (+) No shared_ptr/singleton machinery; lifetime is
  enforceable by reading one function. (−) Correctness depends on the
  unregister discipline — mitigated by the single exit path through the
  post-catch block and asserted by the disconnect-survival test.
- **Related:** [spec-engine.md](spec-engine.md) §2–3.

## ADR-CHAT-3: Argv/constants over config systems

- **Status:** Accepted (v1.1.0 port argument; reaffirmed)
- **Context:** Tests need a non-default port; production demos don't need
  more.
- **Decision:** Port via `argv[1]` (server) / constants (client); no env
  vars, no config files.
- **Consequences:** (+) Zero-config; tests self-contained. (−) Client target
  hardcoded to `127.0.0.1:5208` — a client-side argv is a roadmap nicety
  bundled with the listen-address item.
- **Related:** [spec-backend.md](spec-backend.md) §7.

## ADR-CHAT-4: Self-synchronizing integration tests with a shared_ptr read helper

- **Status:** Accepted (v1.1.0 — after two CI failures taught the lessons)
- **Context:** Threaded-server tests race with registration and can hang on
  reads.
- **Decision:** (1) 300 ms registration grace before the first send; (2) each
  assertion waits for the previous delivery (self-synchronizing order);
  (3) `readLine` helper runs the read on a helper thread with `shared_ptr`
  state and a condition-variable timeout — timed-out readers detach safely;
  (4) C++11 discipline (no init-captures).
- **Consequences:** (+) Deterministic CI; the suite is the delivery
  contract's executable form. (−) Slightly elaborate harness code — justified
  by the two real failure classes it eliminated
  ([commits.md](commits.md) §3).
- **Related:** [spec-ci.md](spec-ci.md) §3.

## ADR-CHAT-5: Start tagging releases (PROPOSED)

- **Status:** Proposed (2026-12-19, documentation pass)
- **Context:** No tags/releases exist; [changelog.md](changelog.md) compare
  links don't resolve.
- **Proposal:** Tag current state `v1.1.0`, publish a GitHub release with the
  changelog notes, tag future versions per the checklist
  ([spec-delivery.md](spec-delivery.md) §5).
- **Consequences:** (+) Addressable versions; rollback targets. (−) None of
  substance.
- **Decision needed from:** repo owner. No action taken in this docs pass.

## ADR-CHAT-6: Boost modernization over compatibility shims

- **Status:** Accepted (v1.1.0)
- **Context:** Boost 1.90 (CI runner) removed `io_service` and
  `address::from_string`; supporting old *and* new APIs would need version
  ifdefs.
- **Decision:** Use the modern names (`io_context`, `make_address`) — both
  available since Boost 1.66, within the declared 1.70+ floor. Keep `-Werror`
  out of the build (warnings visible, not fatal) so future deprecations
  surface without bricking CI.
- **Consequences:** (+) Builds on old and new Boost; no ifdef thicket. (−)
  Contributors on ancient distro Boost (<1.66) must upgrade — acceptable;
  the floor is documented.
- **Related:** [spec-delivery.md](spec-delivery.md) §2; [research-log.md](research-log.md) R1.

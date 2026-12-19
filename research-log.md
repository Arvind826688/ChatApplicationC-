# Research Log

Sources consulted and findings applied during the documentation restoration
(2026-12-19). Format: what was researched → what was learned → where it
landed.

## R1 — Boost 1.90 API removals (verified in this repo's CI history)

**Sources:**
- This repository's CI runs (fetched): compile errors `‘io_service’ is not a
  member of ‘boost::asio’` and `‘from_string’ is not a member of
  ‘boost::asio::ip::address’` on the runner's Boost 1.90 — fixed by
  migrating to `io_context` and `make_address` (runs 50320415336 →
  50321019035 → 50321218502 progression).

**Findings applied:**
- `boost::asio::io_service` (the pre-1.66 alias of `io_context`) and
  `address::from_string` were **removed** in Boost 1.90 — code using them
  fails to compile against new runners even though the project declares
  Boost 1.70+. Documented in [changelog.md](changelog.md) "Changed" and
  [spec-delivery.md](spec-delivery.md) §6 (a MINOR-level portability fix).
- The acceptor constructor's `reuse_addr` defaults to true — the v1.1.0
  review removed a redundant post-construction `set_option` call and
  documented the default ([spec-backend.md](spec-backend.md) §2).

## R2 — Thread-per-connection scalability (the C10K framing)

**Sources:**
- [The C10K problem – Dan Kegel](https://www.kegel.com/c10k.html)
- [C10k problem – Wikipedia](https://en.wikipedia.org/wiki/C10k_problem)
- [OneNoughtOne – Blocking vs non-blocking I/O](https://www.onenoughtone.com/learn/blocking-non-blocking-io/4)

**Findings applied:**
- Thread-per-connection is the classic teaching pattern with a known ceiling
  (~10k threads; 1–8 MB stack each) — the docs present the blocking model as
  the *subject*, with the ceiling documented rather than fought
  ([spec-engine.md](spec-engine.md) §5, [plan.md](plan.md) §2).
- The broadcast's synchronous writes inside the mutex mean one stalled peer
  delays the room — inherent to the model, documented with its roadmap
  mitigation (write timeout) in [spec-engine.md](spec-engine.md) §3 and
  [security.md](security.md) §5.

## R3 — Boost CMake packaging on runners

**Sources:**
- This repository's CI history: `Could not find a package configuration file
  provided by "boost_system"` on Boost 1.90's split packaging; fixed by
  installing `libboost-system-dev` **and** adding a CMake fallback to
  `Boost::headers` (header-only system since Boost 1.69).

**Findings applied:**
- The CMake fallback + explicit apt packages are now both documented
  ([spec-backend.md](spec-backend.md) §5, [spec-start.md](spec-start.md) §5)
  and both are load-bearing in CI ([spec-ci.md](spec-ci.md) §2).
- `std::thread` on Linux requires the threads package — the original
  CMakeLists lacked it (`Threads::Threads` added in v1.1.0).

## R4 — Streambuf/frame-extraction correctness

**Sources:**
- This repository's CI `server.log` diagnosis (NUL `^@` artifacts in
  broadcast lines when using raw `buffers_begin/end` extraction).

**Findings applied:**
- The correct blocking pattern: **hoist the streambuf across reads** (leftover
  bytes persist) and extract lines via `istream`/`getline` — codified in
  [spec-data.md](spec-data.md) §2 and the v1.1.0 fix.
- NUL-strip + empty-line skip added as protocol hygiene after the artifact
  was observed; both documented as the error contract
  ([spec-errors.md](spec-errors.md) §3).

## R5 — Test-harness determinism for threaded servers

**Sources:**
- This repository's CI failures: greeting not delivered (registration race),
  fixed by a 300 ms registration grace period + self-synchronizing message
  flow; timeout-guarded reads needed shared_ptr state to avoid dangling
  locals when detaching a timed-out reader.

**Findings applied:**
- The harness design (grace periods, ordered assertions, shared_ptr read
  helper) documented in [spec-ci.md](spec-ci.md) §3 and
  [decisions.md](decisions.md) ADR-CHAT-4.
- C++11 constraint: no lambda init-captures (C++14) — the helper uses a plain
  capture; codified as a contributor note.

## R6 — OSS/GDPR framing

**Sources:**
- [TermsFeed – Will GDPR affect open-source projects?](https://www.termsfeed.com/blog/gdpr-open-source/)
- [GDPR.eu – privacy notice guidelines](https://gdpr.eu/privacy-notice/)

**Findings applied:**
- A no-storage, no-identity chat gives users controller/processor status over
  their own transient messages; the privacy policy leads with the transient
  property and the console-visibility caveat (the operator can read the
  scrollback) ([privacy-policy.md](privacy-policy.md) §3).

## Accuracy checks performed during restoration

- Verified the repo slug (`ChatApplicationC-` — one trailing dash) via the
  API after a 404 on the guessed name; fetch scripts corrected.
- Verified `broadcast()`'s dead-drop and registry lifetime contract by
  reading `server.cpp` before documenting them.
- Verified the CI run progression (2 failures → success) from run history
  rather than assuming.

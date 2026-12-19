# Commits — Convention & History

Commit conventions plus the verified development history grounding
[changelog.md](changelog.md).

## 1. Convention

Conventional Commits style: `type: imperative summary` (lowercase, no
trailing period, ≤72 chars). Types: `feat`, `fix`, `test`, `ci`, `docs`,
`build` (build-system changes use `build:`).

## 2. Remote-first workflow note

Changes land via the GitHub Contents API (file-by-file commits); each push
triggers CI. The gate is the **final commit of a batch**; intermediate red
runs are expected. Same practice across this org's repos.

## 3. Verified history (v1.0.0 → v1.1.0)

### v1.0.0 — initial implementation (2026-12-18)
Server + client + CMake. The chat's defining bug shipped here: the `clients`
map was declared but never populated — **broadcasts iterated an empty map and
no one ever received a message**.

### v1.1.0 — fixes, tests, CI (2026-12-18)
| Commit | Message | Evidence |
|---|---|---|
| (batch) | fix: register clients so broadcast actually works; drop dead clients, clean up disconnects, no-echo to sender, optional port arg; harden client threads; add integration test suite + CMake test target | 8 files (`a4b131a`…`058423f`) |
| (batch) | ci: add workflow - Boost install, build, engine tests, CLI smoke | `5899b5a` → **run [50320415336](https://github.com/Arvind826688/ChatApplicationC-/actions/runs/50320415336): failure** — `io_service` removed in Boost 1.90 |
| (batch) | build: fall back to header-only Boost when the system component package is missing; install libboost-system-dev in CI | `18d58a1`/`649a946` → **run 50320782390: failure** — `from_string` removed too |
| (batch) | fix: use boost::asio::io_context (io_service alias removed in Boost 1.90) | `27022f9`/`7822d86`/`f7364d9` → **run 50321019035: failure** — build green, runtime tests failed (3/4) |
| (batch) | fix: run_tests.sh must cd to repo root, not its own scripts/ dir | `6068559` → **run 50321551334: failure** — delivery still failing |
| (batch) | ci: print server.log after integration test step for diagnostics | `667f2fb` → run 50322224904: **server.log revealed `^@` NUL artifacts** |
| (batch) | test: self-synchronizing message flow with registration grace period; working server.log diagnostics | `383090f`/`a44c62c` → run 50322731002: failure — 3/4 fail, NUL artifacts confirmed in log |
| (batch) | fix: extract lines via istream/getline (stray NUL bytes from raw buffer iteration broke line equality); compare newline-free lines | `0be91d8`/`1af0e55` → run 50323381450: failure — **1/4 fail**; log shows step-4 ordering bug (broadcast before carol connected) |
| (batch) | fix: strip NUL bytes from protocol lines; test step 4 connects carol before bob broadcasts (broadcasts only reach connected clients) | `ce54151`/`a0ef1ce` → **run [50323991777](https://github.com/Arvind826688/ChatApplicationC-/actions/runs/50323991777): success** — all 4 assertions green |

### Documentation restoration (2026-12-19)
`docs:` batch adding the 22-file documentation system with README
cross-links. Gate: CI (build + 4 assertions) must stay green after the push.

## 4. Lessons encoded

1. **Diagnose from runtime logs, not guesses** — three CI iterations failed
   on runtime behavior the build couldn't see; adding `server.log` output to
   CI turned speculation into evidence (NUL artifacts, broadcast ordering).
2. **Broadcast-only-to-connected is a contract** — test step 4 originally
   broadcast *before* carol connected; the fix moved the connect first. The
   assertion now encodes the real semantics.
3. **Fix harness races structurally** — grace periods + self-synchronizing
   flow + shared_ptr read state removed the flake class without sleeps in
   assertion paths.
4. **External library majors break CI before code review can** — Boost 1.90's
   removals were only discoverable by building on the runner; the modern-API
   migration is now pinned by CI.
5. **`test X` ordering matters in threaded tests** — each assertion waits on
   the previous delivery; nothing depends on unsynchronized timing beyond the
   documented grace periods.

## 5. Documentation commits

Docs land as `docs:` commits. Docs-only batches must not touch `server.cpp`,
`client.cpp`, `test_chat.cpp`, `CMakeLists.txt`, or `scripts/` — CI (build +
integration tests) is the no-regression guard on every docs push
([spec-ci.md](spec-ci.md)).

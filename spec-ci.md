# Spec — CI (spec-ci)

Continuous integration design and the definition of green.

## 1. Pipeline (`.github/workflows/ci.yml`)

```yaml
triggers:  push → main, pull_request → main, workflow_dispatch
permissions: contents: read

jobs:
  build-test (ubuntu-latest, g++ C++11)
    - checkout
    - Install Boost:  apt-get libboost-all-dev libboost-system-dev
    - Toolchain versions: g++ | cmake
    - Configure and build:  cmake -S . -B build && cmake --build build
    - Run integration tests:
        bash scripts/run_tests.sh || status=$?
        [ "$status" -ne 0 ] && { echo "--- server.log ---"; cat server.log; exit $status; }
```

Green run: [50323991777](https://github.com/Arvind826688/ChatApplicationC-/actions/runs/50323991777).

## 2. Gates and why each exists

| Gate | Catches | Local equivalent |
|---|---|---|
| Boost install (both packages) | component-vs-headers packaging drift on runners | apt install |
| cmake configure + build | compile breaks; Boost API deprecations (io_service, from_string both bit this repo) | same commands |
| Integration tests | registry/broadcast/echo/cleanup regressions over real TCP | bash scripts/run_tests.sh |
| server.log on failure | runtime diagnosis (found the NUL-byte artifact bug this way) | cat server.log |

## 3. Test portfolio (4 assertions + harness)

| # | Assertion | Protects |
|---|---|---|
| 1 | Bob's greeting delivered to Alice | registration + broadcast + no-echo (sender excluded) |
| 2 | Alice's reply delivered back to Bob | bidirectional delivery |
| 3 | `bob.available() == 0` after grace | no-echo guarantee |
| 4 | Carol (post-disconnect) receives Bob's next line | dead-client drop + accept-loop health |

Harness properties:
- Server booted with the test port, stdout→`server.log`, EXIT trap reaps it.
- 300 ms grace periods cover thread-spawn latency (registration before first
  send); message flow is self-synchronizing (each assertion waits for the
  previous delivery).
- Timeout-guarded `readLine` helper: helper thread + condition_variable with
  `shared_ptr` state — a timed-out reader is detached without dangling
  references (C++11-safe: no init-captures).

## 4. Design decisions

- **Live server in tests** (not mocks) — the bugs this repo fixed (registry
  never populated, NUL artifacts, broadcast stalls) are all integration-class;
  unit tests of a mutex wouldn't have caught any of them.
- **server.log printed only on failure** — green runs stay terse; red runs
  carry the diagnosis.
- **`libboost-system-dev` explicitly installed** alongside `libboost-all-dev`
  — the 1.90 split-packaging failure mode; belt and suspenders with the CMake
  fallback ([research-log.md](research-log.md) R3).
- **No deployment job** — releases are manual tags ([spec-delivery.md](spec-delivery.md) §5).

## 5. Hygiene rules

1. Main stays green; docs-only pushes included (build+tests are the
   no-regression guard).
2. Behavior changes land with a matching `test_chat.cpp` assertion in the
   same batch ([commits.md](commits.md)).
3. Runner deprecation warnings (Node 20→24 action runtime) tracked,
   non-blocking.

## 6. Extending CI (proposed, not promised)

| Candidate | Value | Cost |
|---|---|---|
| UBSan/ASan build of chat_test | memory-safety signal for the pointer registry | build matrix arm |
| Second compiler (clang) job | portability signal | runner time |
| Protocol fuzz (random bytes to a client) | robustness of the line parser | small custom harness |

Tracked on the [roadmap](roadmap.md) maintenance bucket.

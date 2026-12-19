# Spec — Delivery (spec-delivery)

Build, packaging, release process, and environments.

## 1. Packaging shape

| Aspect | Value |
|---|---|
| Distribution | source repository (clone & cmake) — declared form |
| Build system | CMake ≥ 3.10 (single source of truth; the old duplicate Makefile was removed) |
| Artifacts | `chat_server`, `chat_client`, `chat_test` |
| Dependencies | Boost 1.70+ (system component **or** headers-only), pthreads |
| Compiler | C++11 (GCC/Clang; CI = Ubuntu g++) |

## 2. Build recipes

```bash
cmake -S . -B build
cmake --build build            # all three targets
cmake --build build --target chat_server   # one target
bash scripts/run_tests.sh      # build assumed; boots server + runs chat_test
```

- CMake option notes: `CMAKE_CXX_STANDARD_REQUIRED ON` (no silent standard
  decay); `find_package(Boost … QUIET COMPONENTS system)` with the
  header-only fallback path and a `message(STATUS)` saying which was chosen.
- Dependency tracking is CMake-native (no `-MMD` machinery needed).

## 3. Environment & secrets

No secrets, no env vars, no config files — argv and constants only
([spec-backend.md](spec-backend.md) §7). `.gitignore` covers `build/`, `*.o`,
`server.log`.

## 4. Environments

| Environment | Status | Notes |
|---|---|---|
| Linux + g++ (CI) | ✅ verified | the compatibility contract |
| Linux + clang | expected | plain C++11/Boost |
| macOS + Homebrew | expected | `brew install boost`; cmake finds it |
| Windows/MSVC | untested | POSIX threads + bash test script are the blockers — documented honestly, not claimed |

## 5. Release process (checklist)

1. CI green ([spec-ci.md](spec-ci.md)).
2. [changelog.md](changelog.md) updated with date + compare link.
3. README status/badges refreshed.
4. Tag + GitHub release `vX.Y.Z` with changelog notes — **proposed to start**
   (no tags yet; [decisions.md](decisions.md) ADR-CHAT-5).

## 6. Versioning

SemVer on behavior:
- MAJOR: wire-protocol change that breaks old clients against a new server
  (e.g. mandatory identity line).
- MINOR: additive options/behavior with defaults preserved (port arg in
  1.1.0 was borderline — shipped as MINOR since the default is unchanged).
- PATCH: fixes (1.1.0's broadcast repair is honestly MINOR — it made the
  product work as first claimed).

## 7. Artifacts inventory

| Artifact | Location |
|---|---|
| Server/client sources | `server.cpp`, `client.cpp` |
| Integration tests | `test_chat.cpp`, `scripts/run_tests.sh` |
| Build | `CMakeLists.txt` |
| CI | `.github/workflows/ci.yml` |
| Docs | this 22-file system |
| LICENSE | MIT |

## 8. Rollback

No published binaries ⇒ rollback = checkout an earlier commit/tag and rebuild;
all build inputs are in-repo (Boost comes from the system).

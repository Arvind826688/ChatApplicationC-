# Spec — Visual (spec-visual)

Presentation standards for console output, docs diagrams, and naming.

## 1. Server console contract

```
chat server listening on port 5208
client connected (1 online)
<chat lines verbatim>
client disconnected (1 online)
```

| Rule | Detail |
|---|---|
| Lowercase, sentence-style | "chat server listening on port N" |
| Counts in parentheses | "(N online)" — read under the mutex |
| Chat lines echoed verbatim | the console is also the conversation log |
| `std::endl` (flush) | each event is immediately visible |
| Errors → stderr | session exceptions ("Exception in session: …") |

## 2. Client console contract

| Rule | Detail |
|---|---|
| Incoming lines printed + flushed | interleaves with typing (honest CLI limitation, documented) |
| Disconnection | leading `\n` so the message doesn't glue onto a partial line |
| Errors single-line | "Send failed: …", "Exception: …" |
| Usage line on bad argc | `Usage: ./chat_client <Name>` |

## 3. Test output contract

```
two clients connected
  PASS: greeting delivered to other client
  PASS: reply delivered back to first client
  PASS: sender does not receive own message
  PASS: server survives disconnects and serves new clients
all chat integration tests passed
```

| Rule | Detail |
|---|---|
| Two-space indented `PASS:`/`FAIL:` | greppable |
| Failure summary line | "N test(s) failed" |
| Exit codes | 0 all-pass · 1 any-failure · 2 usage |

## 4. Documentation diagrams

- `flowchart LR`: clients → server → session threads → registry → broadcast
  (the data path is the architecture here).
- Tables over prose for error catalogs, gates, and knobs.

## 5. Naming conventions

| Kind | Convention | Examples |
|---|---|---|
| Binaries | snake_case with `chat_` prefix | `chat_server`, `chat_client`, `chat_test` |
| Functions | snake_case | `send_msg`, `recv_msg`, `broadcast`, `session` |
| Types | PascalCase | `tcp`, (boost types) |
| Constants | UPPER | `SERVER_PORT`, `IP_ADDRESS` |
| Docs files | kebab-case | `spec-engine.md`, `play-listing.md` |

## 6. Badges (README header)

| Badge | Source |
|---|---|
| CI workflow | GitHub Actions badge (branch=main) |
| C++ standard | static `C++11` shield |
| License | MIT shield |

## 7. Documentation voice

- Present tense, direct ("The registry holds pointers…").
- Failure modes documented where the code that handles them lives.
- Statuses exactly: **Implemented**, **Planned**, **Proposed**, **Out of
  scope** ([plan.md](plan.md), [decisions.md](decisions.md)).

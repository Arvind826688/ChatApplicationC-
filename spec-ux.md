# Spec — UX (spec-ux)

CLI experience for server operators and chat users.

## 1. Audiences

| Persona | Surface | Need |
|---|---|---|
| Learner (primary) | three terminals | see a threaded TCP server and broadcast work |
| Operator | server stdout | know who connected, how many are online |
| Contributor | tests | assertable behavior |

## 2. Server experience

```
$ ./build/chat_server
chat server listening on port 5208
client connected (1 online)
client connected (2 online)
#new client: Bob
Bob: hi Alice
client disconnected (1 online)
```

- Every connection/disconnection logs an online count — the room's health at
  a glance.
- Chat lines are echoed to the console verbatim (the server is also a log of
  the conversation).
- Startup names the port immediately (the port argument's feedback).
- Invalid port: `invalid port: abc` + exit 1 — no partial startup.

## 3. Client experience

```
$ ./build/chat_client Alice
#new client: Bob          ← incoming lines interleave with typing
Bob: hi Alice
hi back
^C / quit
```

| Situation | Behavior |
|---|---|
| Connect fails | `Exception: …` + exit 1 (server down, wrong port) |
| Send fails (server died) | `Send failed: …` + exit 1 |
| Recv fails (server closed) | `\nDisconnected from server.` + exit 0 — clean, not a crash |
| `quit` typed | socket closed, process exits 0 immediately |
| Any line typed | broadcast as `Alice: <line>` to everyone else |
| Incoming while typing | recv thread prints immediately (interleaves; no readline windowing — an honest CLI limitation) |

The greeting convention (`#new client: <name>`) gives other clients a join
signal until server-side identity lands ([roadmap.md](roadmap.md) §1).

## 4. Feedback principles

1. **Counts, not names** — presence is a number; identities are chat content
   until the roadmap's identity item.
2. **Exit codes mean it** — 0 = clean (quit/disconnect); 1 = operational
   failure. Scripts can supervise.
3. **Failures name the operation** — "Send failed", "Disconnected from
   server", "invalid port" — no bare `what()` dumps without context.
4. **No banners beyond the useful** — the server prints two lines at startup
   (port + first connect) and nothing else.

## 5. Error-message style

Lowercase, specific, single line (`client disconnected (1 online)`,
`Send failed: Broken pipe`) — asserted in tests where the contract matters
([spec-errors.md](spec-errors.md) §6).

## 6. UX anti-goals (scope)

No colors/ncurses, no readline/history (blocking `getline` per line), no
JSON/structured logging, no /commands beyond `quit`. These are the blocked-
IO teaching model's shape, not oversights ([plan.md](plan.md) §2,
[decisions.md](decisions.md) ADR-CHAT-1).

# Spec — Data (spec-data)

The wire protocol, message framing, and server-side state.

## 1. Protocol

Line-oriented UTF-8 text over TCP:

| Direction | Frame | Meaning |
|---|---|---|
| client → server | any bytes terminated by `\n` | one chat line; broadcast verbatim to others |
| server → client | the same line, `\n`-terminated | broadcast copy |
| client → server | line `quit` | client-side command: close socket, exit 0 (never broadcast) |

- There is **no server-side framing** beyond "read until newline" — what you
  send (minus the newline) is what everyone else gets.
- The first line is conventionally `#new client: <name>` (client behavior);
  the server treats it as an ordinary line (identity protocol is roadmap §1).
- Blank lines (after NUL-strip) are dropped silently.
- No message size cap yet — a newline-less stream grows the buffer
  ([roadmap.md](roadmap.md) §2; documented resource boundary).

## 2. Framing mechanics (the part that had bugs)

```
streambuf buf;                       // hoisted: persists across reads
while (true) {
    read_until(sock, buf, "\n");     // may return MORE than one line
    istream is(&buf);
    getline(is, line);               // consumes exactly one line
    …
}
```

- `read_until` can deliver multiple messages in one TCP segment; the streambuf
  **must persist** across iterations so leftover bytes aren't lost — the
  v1.1.0 fix (the original per-iteration buffer lost nothing but the raw-
  iterator extraction injected NUL bytes).
- `getline` extracts exactly one line and consumes the `\n` from the buffer.
- NUL bytes (`\0`) — which surfaced as `^@` artifacts in CI logs — are erased
  from each line before broadcast; lines that become empty are skipped.

## 3. Server state

| Structure | Guard | Contents |
|---|---|---|
| `connections` | `mtx` (std::mutex) | `unordered_set<tcp::socket*>` — pointers to sockets owned by session threads' stack frames |

Lifetime contract: a session inserts its socket pointer on start and erases
it before its stack frame dies (normal return or caught exception) — pointers
are never stale while in the set. Broadcast also erases failed peers inside
the same locked pass.

Per-session state: the `streambuf` and the read loop live on the session
thread's stack — no cross-thread sharing beyond the registry.

## 4. Client state

| Piece | Thread | Behavior |
|---|---|---|
| socket + greeting | main | connect → send `#new client: <name>\n` → spawn threads → join send thread |
| `send_msg` | thread 1 | getline(stdin) → `quit` ⇒ close+exit(0) → else write `<name>: <line>\n` |
| `recv_msg` | thread 2 | `read_until("\n")` → print + flush; on any error: "\nDisconnected from server." + exit 0 |

Two globals (`name`, `message`) are written by the send thread only — no
cross-thread data race (recv touches neither).

## 5. Message flow (delivery contract)

```mermaid
sequenceDiagram
    participant A as Alice
    participant S as Server
    participant B as Bob
    A->>S: "#new client: Alice\n"
    S->>B: "#new client: Alice\n"   (broadcast, minus Alice)
    B->>S: "Bob: hi Alice\n"
    S->>A: "Bob: hi Alice\n"
    Note over A,S: Alice disconnects
    B->>S: "Bob: still here\n"
    S-->>C: (nothing to old peers; dead ones dropped)
    C->>S: connect (Carol)
    B->>S: "Bob: still here\n"
    S->>C: "Bob: still here\n"
```

Every arrow above is asserted by `test_chat.cpp` (assertions 1–4).

## 6. Data hygiene

| Concern | Handling |
|---|---|
| Partial lines | held in the persistent streambuf until `\n` arrives |
| NUL injection | stripped per line |
| Empty lines | skipped |
| Oversized lines | unbounded today — documented gap ([roadmap.md](roadmap.md) §2) |
| Encoding | bytes passed through; no UTF-8 validation ([spec-i18n.md](spec-i18n.md) §2) |
| Privacy | nothing stored — messages exist only in transit and on peers' screens ([privacy-policy.md](privacy-policy.md) §3) |

# Security (security.md)

Threat model for ChatApplicationC-- — an **unauthenticated, unencrypted,
broadcast-everything TCP chat**. Posture: a LAN-trust teaching tool; every
exposure beyond that is a deliberate risk.

## 1. Security stance (plain statement)

Anyone who can reach the server's port can join and read/write the room.
There is no auth, no TLS, no rate limiting, and no identity enforcement —
names are client-claimed strings. The project demonstrates the blocking
thread-per-connection pattern; access control is explicitly out of scope
([plan.md](plan.md) §2, [decisions.md](decisions.md) ADR-CHAT-1).

## 2. Threat model (STRIDE-lite)

| Threat | Vector | Status |
|---|---|---|
| Spoofing | any client may claim any name (and change it per message, since the server doesn't enforce the greeting) | **Accepted** (roadmap §1 adds server-side identity) |
| Tampering | a peer can flood/spoof messages impersonating others | **Accepted** — no origin integrity in a name-optional protocol |
| Repudiation | no audit trail (console echo only) | **Accepted** |
| Information disclosure | messages readable by anyone on the network; **plaintext TCP** — no TLS | **Accepted** for LAN; internet exposure is disqualified by §3 |
| Denial of service | unbounded line length (buffer growth); broadcast stall via a slow peer; connection flood | **Partially mitigated** — dead-peer drop exists; size cap + write timeout + rate limit are roadmap items |
| Elevation of privilege | no roles | n/a |

## 3. Network exposure guidance

| Deployment | Posture |
|---|---|
| localhost | intended default for demos |
| trusted LAN | fine for non-sensitive chat |
| internet | **do not** — no TLS/auth/rate-limits; a TCP proxy with TLS + auth would be prerequisite (not shipped; [plan.md](plan.md) §2) |

Binding to localhost is currently hardcoded client-side only; the server
binds all interfaces — restricting it is a roadmap item (§5, listen-address
argument).

## 4. Implemented hardening (verified)

| Control | Where | Verification |
|---|---|---|
| Dead-peer drop | `broadcast()` catches per-write failures and erases the peer in the same locked pass | underpins test assertion 4 (server survives disconnects) |
| Session unregistration | post-exception erase in `session` — no registry leak on crashes | pointer-lifetime contract ([spec-engine.md](spec-engine.md) §2) |
| NUL-byte strip | line protocol hygiene (embedded-NUL games die at the door) | added after CI `server.log` diagnosis |
| Client crash containment | every thread catches; no `std::terminate` paths | v1.1.0 fix |
| Port validation | `atoi` bounds check before bind | `main()` guard |

## 5. DoS surface (the blocking model's honest costs)

| Vector | Bound today | Path |
|---|---|---|
| Newline-less stream (buffer growth) | none — unbounded | roadmap §2 (size cap) |
| Slow/stalled peer | stalls the room's broadcast while its write blocks | roadmap §3 (write timeout) |
| Connection flood | OS backlog only | roadmap §4/§6 (limits) |
| Line flood (rate) | none | roadmap §6 (rate ceiling) |

These are inherent to synchronous thread-per-connection IO — the model this
project teaches. The mitigations stay within the model (they don't require
async).

## 6. Supply chain

Two declared dependencies: Boost (system packages) and the C++ standard
library. No package manager downloads at build time beyond the distro;
CI installs distro Boost with `permissions: contents: read` and no secrets.

## 7. Reporting

Personal educational project — no bounty/SLA. Open an issue at
https://github.com/Arvind826688/ChatApplicationC-/issues; for anything you'd
rather not post publicly, say so in the issue and the maintainer will follow
up. "Anyone on the network can join and read everything" is a documented
property (§2), not a disclosure-worthy bug.

# Privacy Policy

**Effective date:** 2026-12-19 · **Project:** ChatApplicationC-- ·
**Maintainer:** Arvind826688 (UnnatSystems)

## 1. Scope

This policy covers the ChatApplicationC-- **software** (source, docs, CI) and
its **repository** on GitHub. The software is self-hosted: whoever runs the
server operates it — and the server is a broadcast medium by design.

## 2. The short version

The chat stores **nothing**. Messages exist in transit (TCP buffers) and on
participants' screens — the server keeps no history, writes no files, and
logs no content beyond echoing lines to its console. There are **no
accounts, no identities, no cookies, no telemetry, and no outbound calls**.
The only network surface is the server you started.

## 3. Data the software processes (all transient)

| Data | Where | Lifetime |
|---|---|---|
| Chat messages | TCP buffers → peers' terminals; echoed to the server console | milliseconds in transit; console scrollback if the operator keeps it |
| Names (client-claimed) | inside message text | same |
| Connection metadata (ports) | kernel state only | not read, not logged |
| Nothing else | — | — |

**Shared-by-design:** every message is broadcast to every connected client in
plaintext. Don't say anything in a room you wouldn't say on a whiteboard in
that room ([security.md](security.md) §2). The operator running the server
can read the console — i.e., the conversation.

## 4. Data the project's infrastructure processes (GitHub)

Repository interactions are governed by [GitHub's Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-privacy-statement).
CI checks out public source, installs distro Boost, builds, and runs tests
that generate their own synthetic messages — no user data exists for it to
touch; no secrets are used (`permissions: contents: read`).

## 5. Your rights

- **App data:** you are the controller and processor of your own messages —
  they're on your screen and nowhere durable. Erasure = close the client (and
  the server operator may clear console scrollback).
- **Repository data:** for personal data in commits/issues you authored,
  open an issue and the maintainer will assist via GitHub's supported
  processes.
- The project performs no processing of personal data on behalf of its users
  ([research-log.md](research-log.md) R3 records the OSS-GDPR analysis).

## 6. Children

General-audience developer tool; no personal data is collected from anyone
by the project itself.

## 7. Changes

Material changes land as commits to this file with a new effective date and
a [changelog.md](changelog.md) note. Any feature that adds persistence,
logging of content, or identity storage (none are planned; identity is a
roadmap protocol item that would carry a privacy re-review) requires a plan
revision and ADR first.

## 8. Contact

Open an issue at https://github.com/Arvind826688/ChatApplicationC-/issues.

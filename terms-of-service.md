# Terms of Service

**Effective date:** 2026-12-19 · **Project:** ChatApplicationC-- ·
**Maintainer:** Arvind826688 (UnnatSystems)

These terms govern use of the ChatApplicationC-- **source code, documentation,
and repository services** (issues, PRs, CI). By cloning, building, or
contributing, you agree to them. The code is MIT-licensed
([LICENSE](LICENSE)); these terms add repository-usage expectations and do
not narrow the license.

## 1. License grant

MIT: use, copy, modify, merge, publish, distribute, sublicense, and sell —
with the copyright/permission notice retained. Personal and commercial use
both permitted.

## 2. What this software is (and is not)

An **educational multi-client TCP chat**: unauthenticated, plaintext,
broadcast-to-everyone, in-memory only. It is not: a secure messenger, a
moderated platform, or a durable archive. Names are client-claimed; anyone
on the network can join and read everything ([security.md](security.md) §2).
Use it accordingly.

## 3. Acceptable use

For repository services (issues, PRs, Actions):

- Be civil; no harassment, hate, or abuse ([GitHub Community Guidelines](https://docs.github.com/en/site-policy/github-terms/github-community-guidelines) as baseline).
- No spam, advertising, or off-topic flooding; no malicious payloads in
  issues/PRs; no CI abuse (mining, fuzz-DoS).
- If you *operate* an instance for others: you set the rules for your
  instance; these terms govern only the code and the repo services.
- Do not use the software to impersonate real people at scale or to distribute
  illegal content — the tool's anonymity is a property of a demo, not a
  shield for abuse.

The maintainer may remove content or restrict repository features for
violations.

## 4. Contributions

- Welcome within the documented scope ([plan.md](plan.md) §2) — the blocking
  thread-per-connection model is the subject; async rewrites and TLS are plan
  revisions ([decisions.md](decisions.md) ADR-CHAT-1).
- Contributions are licensed back under MIT (standard PR licensing).
- You confirm you have the rights to submit what you submit.
- Conventions: [commits.md](commits.md); behavior changes need a matching
  `test_chat.cpp` assertion in the same change; architectural proposals go
  through an ADR entry first.

## 5. Warranty and liability

Per the MIT license: provided **"AS IS", WITHOUT WARRANTY OF ANY KIND**; the
authors are **not liable** for any claim or damages. For a chat tool this
concretely includes: **no message confidentiality** (plaintext, broadcast),
**no durability** (in-memory), and **no availability guarantees** (blocking
model limitations documented in [spec-engine.md](spec-engine.md) §5 and
[security.md](security.md) §5).

## 6. Availability

Best-effort, zero-SLA personal project. Tags/releases per
[spec-delivery.md](spec-delivery.md) §5 (proposed to start —
[decisions.md](decisions.md) ADR-CHAT-5); support via issues when the
maintainer has bandwidth.

## 7. Third-party services

- **GitHub** hosts the project under [GitHub's Terms](https://docs.github.com/en/site-policy/github-terms/github-terms-of-service).
- The software contacts nothing (no CDNs, no telemetry, no update checks) —
  the only network traffic is the chat itself between your clients and server.

## 8. Changes to these terms

Changes land as commits to this file with a new effective date and a
[changelog.md](changelog.md) note. Continued use of repository services after
a change constitutes acceptance; downloaded code remains under the license
(and these terms as of your download).

## 9. Contact

Open an issue at https://github.com/Arvind826688/ChatApplicationC-/issues.

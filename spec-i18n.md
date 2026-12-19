# Spec — i18n (spec-i18n)

Internationalization, encoding, and localization posture.

## 1. Current state (and why)

- **UI language:** English only — server console lines, client prompts/usage,
  test labels.
- **No i18n framework** — C++ has no standard story here; the message set is
  tiny and behavior-adjacent. Recorded posture, consistent with the org's
  other repos.

## 2. What is already encoding-safe

| Aspect | State |
|---|---|
| Message transport | raw bytes over TCP — the protocol is encoding-agnostic; what you send is what peers get |
| Line framing | `\n` byte framing only — `\r\n` senders leave a trailing `\r` (stripped nowhere; noted as a quirk, harmless in terminals) |
| NUL handling | NUL bytes are stripped server-side (the v1.1.0 fix) — embedded-NUL attacks on the line protocol are dead |
| Message content | arbitrary bytes; no validation, no transcoding — clients display whatever peers send |
| Names | taken from argv (bytes); no validation beyond argc |
| Sorting/comparison | none performed |

## 3. Boundaries (documented, accepted)

- **No UTF-8 validation** — invalid byte sequences pass through; terminals
  render replacement chars. The protocol treats bytes as opaque.
- **No width/RTL handling** — console rendering is the terminal's job.
- **English console strings** — operators elsewhere read English.

## 4. Rules for contributors

1. Keep message framing byte-oriented (never assume UTF-8 boundaries in
   framing logic).
2. Feed `<ctype.h>` functions `unsigned char` (the codebase's existing
   pattern — signed-char UB avoidance).
3. Console strings stay ASCII; content passes through untouched.
4. Wording changes ride with asserting tests ([commits.md](commits.md) §4).

## 5. Revisit triggers

Open an ADR before changing if: a GUI/web front end is added (localized
strings), or message metadata (timestamps, structured fields) enters the wire
format — either would move the protocol from "bytes" to "encoded text with
semantics" ([plan.md](plan.md) §2 scope note).

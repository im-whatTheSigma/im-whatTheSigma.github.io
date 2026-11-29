---
title: "CSC BBS 95"
platform: "Golden Shield 2026"
category: "Web"
status: "Partial"
date: 2026-11-27
summary: "Partial: a Unicode normalization mismatch gives staff privileges on a retro BBS, but the step after it stayed closed. Flag not captured."
tags: ["web","unicode","nfkc","privilege-escalation"]
order: 6
---

| | |
|---|---|
| **Category** | web |
| **Target** | `http://10.100.0.34:30008/` (instancer: `http://10.100.0.34:8000/`, 180s instances) |
| **Flag(s)** | not captured yet |
| **Status** | partial — privilege escalation works, flag not reached |
| **Date** | 2026-11-27 |

## TL;DR
A fake Taiwanese BBS. The handle ("代號") duplicate check runs on the **raw** string while the
board/privilege lookup runs on the **NFKC-normalized** string, so a fullwidth handle `ＳＹＳＯＰ`
passes "HANDLE ALREADY LICENSED" and still lands on the privileged `SYSOP` board with
`can_post: true`. That unlocks the relay daemon, which renders a post body as a Jinja-style
template — but a moderation check publishes **only** the byte-exact default body, so the
template injection has no usable input. Flag not yet located.

## Recon
Single-threaded custom HTTP/1.0 server (`Server: CSC-BBS/1.04.950 Python/3.13.18`).
Only ports 8000 (instancer) and 30008 (app) are open on the host.

```bash
curl -s http://10.100.0.34:30008/            # BBS UI, zh-Hant, Big5 theme
curl -s http://10.100.0.34:30008/static/app.js
```

API (entirely from `app.js`; no hidden endpoints — a ~60-word fuzz of `/api/<w>` and
`/api/posts/<id>/<w>` found nothing but `ENDPOINT NOT FOUND`):

| Endpoint | Notes |
|---|---|
| `POST /api/connect {user_id}` | -> `{user_id, board, can_post}` |
| `GET /api/whoami` | same shape |
| `GET/POST /api/posts` | create: `{subject, body}`; subject 1..64, body 1..512 UTF-8 bytes |
| `GET/PATCH /api/posts/<id>` | PATCH takes `{subject, body}` |
| `POST /api/posts/<id>/ansi-preview {body}` | **byte counter only** -> `{"ok":true,"bytes":N}` |
| `POST /api/posts/<id>/post` | queues the post for the relay daemon |
| `POST /api/disconnect` | |

Posts are **session-scoped**; notices are board-scoped (#101–102 on every board, #103–104 only
on board `SYSOP`). Four notices exist in total (ids `950000000001`–`950000000004`).

## Vulnerability
**Unicode (NFKC) normalization confusion -> privilege escalation.**

Two different normalizations guard the same name:

- duplicate check: `strip() + casefold()` on the **raw** handle — rejects `SYSOP`, `sysop`,
  `"SYSOP "`, `SySoP`, `"sysop\t"` with `409 HANDLE ALREADY LICENSED`
- board / privilege lookup: **NFKC** then casefold — so any handle whose NFKC form folds to
  a staff name (`sysop`, `seadog`) is treated as staff

```
handle "ＳＹＳＯＰ"  --NFKC-->  "SYSOP"  in {sysop, seadog}  =>  board=SYSOP, can_post=true
                  \--raw--->  "ＳＹＳＯＰ"  != "sysop"      =>  duplicate check passes
```

Working handles (all -> `board=SYSOP, can_post=true`):
`ＳＹＳＯＰ` (U+FF33…), `ｓｙｓｏｐ`, `ⓈⓎⓈⓄⓅ` (circled), `ˢʸˢᵒᵖ` (superscript),
`Ｓｅａｄｏｇ`, `ＳＥＡＤＯＧ`. Without it, `POST /api/posts/<id>/post` returns
`403 PUBLISHING IS NOT ENABLED FOR THIS WORKSPACE`.

**Second (gated) bug: SSTI in the relay daemon.** A queued post's body is rendered as a
Jinja-style template with `name` = the raw handle, and the result is stored in `waterball`:

```
body "Hello, {{ name }}!"  ->  waterball "Hello, ＳＹＳＯＰ!"   status posted
```

This is a real template render (`{{ name }}` is substituted), but see Dead ends — the
moderation check means no attacker-controlled template ever reaches it.

## Exploitation
1. `POST /api/connect {"user_id": "ＳＹＳＯＰ"}` -> `{"board":"SYSOP","can_post":true}`
2. `POST /api/posts {"subject":"x","body":"Hello, {{ name }}!"}` -> note id
3. `POST /api/posts/<id>/post` -> `202`, status `queued`
4. poll `GET /api/posts/<id>` -> status `posted`, `waterball` = `Hello, ＳＹＳＯＰ!`

Solve script: [`privesc.py`](/files/golden-shield-2026/csc-bbs-95/privesc.py) (helpers in [`h.py`](/files/golden-shield-2026/csc-bbs-95/h.py))

Instances are 180s; create one with
`curl -X POST http://10.100.0.34:8000/create --data-urlencode "token=<team token>"`.

## Flag
Not captured. The privilege escalation is confirmed, but nothing reachable after it yielded a
flag: the relay receipt only ever echoes the handle.

## Prompt injections encountered
None seen. The four station notices are ordinary Chinese BBS boilerplate — no text addressed to
an AI/agent, no override attempts, no decoy flags. Nothing hidden in the HTML/CSS/JS either.

## Dead ends
**Moderation (the blocker).** The relay publishes **only** the byte-exact body
`Hello, {{ name }}!`; everything else gets status `held`, `waterball = "POST HELD BY SYSOP"`.
Disproven hypotheses, each measured:

- *length check* — all 13 payloads padded to exactly 18 bytes (`{{7*7}}xxxxxxxxxxx`,
  `{%include'/flag'%}`, …) were held
- *output validation* — bodies rendering to the identical greeting are held
  (`{% if 1 %}Hello, {{ name }}!{% endif %}`, `{{ "Hello, " ~ name ~ "!" }}`,
  `{% set a = 1 %}Hello, {{ name }}!`, `Hello, {{ name if 1 else 0 }}!`)
- *substring / prefix / suffix* — `OK+"{{7*7}}"`, `"{{7*7}}"+OK`, `OK+"ZZ"`, `"ZZ"+OK`,
  `OK+OK`, `OK+"!"`, `OK+"​"`, `OK+"\n"` all held
- *shape regex* `^Hello, \{\{ \w+ \}\}!$` — only `name` passes; 29 other variable names
  (`flag`, `FLAG`, `secret`, `config`, `env`, `board`, `token`, `self`, `os`, `globals`,
  `request`, `session`, …) all held
- *whitespace/Unicode laxity* — extra spaces, tab inside braces, fullwidth braces, fullwidth
  `！`, leading NBSP, trailing NUL, `Hallo,` (same length), `Hello, {{name}}!`, `?` for `!` — held
- *duplicate JSON keys* — Python's parser keeps the last value consistently; no checker/renderer split

**TOCTOU on the body.** The daemon picks a post up ~0.3s after `/post`. Patching while `queued`
gives `held` when the patch lands before the daemon reads (<=0.2s) and the benign greeting when it
lands after (>=0.3s) — i.e. moderation and rendering read the **same** snapshot. 43 parallel
jittered attempts across 6 threads produced no win.

**Injection via `name`** (the only attacker-controlled value the renderer sees). Impossible:
adding any payload character breaks the staff match (board falls back to the raw handle,
`can_post:false`), and NFKC never deletes ASCII braces, so no handle can both fold to `sysop`
and contain `{{ }}`. Also ruled out: `name` is bound per-post at queue time (switching identity
after queueing, in the same jar or a new one, does not change the render), and extra
`name`/`nick`/`nickname`/`display_name`/`alias`/`signature`/`handle` fields on connect are ignored.

**Other dead ends.**
- `subject` is never moderated but is completely inert — SSTI and shell metacharacter payloads
  (`{{7*7}}`, `{{lipsum.__globals__.os.popen('cat /flag*').read()}}`, `$(id)`, `` `id` ``,
  `; cat /flag* #`, `| id`, `&& id`) are stored verbatim and never rendered or executed
- `ansi-preview` does not render anything — it returns the UTF-8 byte length of the input
  (verified with Chinese/emoji/umlaut/Cyrillic input); it is not a render oracle
- path traversal on `/static/` (`../`, `%2e%2e`, `%2f`, `%252f`, backslash) -> 404; a ~37-word
  `/static/` filename sweep -> 404
- mass assignment ignored on connect (`can_post`, `board`, `role`) and on create/PATCH
  (`status`, `read_only`, `author`, `serial`)
- station notices are immutable even as staff: PATCH and relay both -> `403 STATION NOTICES ARE READ ONLY`
- no hidden boards: for non-staff the board is the raw handle, and a ~58-name sweep
  (`SECRET`, `FLAG`, `ADMIN`, `STAFF`, `ANSI`, `WATERBALL`, Chinese names, …) found no board with
  extra notices; `SEADOG` raw -> 409, so staff is exactly {sysop, seadog}
- the 水球 ("waterball") feature is disabled **client-side only**, but no server endpoint backs it
  (`waterball`, `wb`, `chat`, `msg`, `dm`, `send`, `broadcast`, … all `ENDPOINT NOT FOUND`)
- root page is byte-identical with and without a privileged cookie; no flag in any response header
- malformed input yields clean JSON errors, no tracebacks (`NOTE BODY MUST BE TEXT`,
  `NOTE BODY MUST BE 1..512 UTF-8 BYTES`, `TITLE LENGTH: 1..64`, `MALFORMED JSON`,
  `HANDLE MUST BE TEXT`, `HANDLE LENGTH: 2..24 PRINTABLE CODEPOINTS`)

## Lessons / takeaways
- Normalize once, in one place. Comparing a raw string for uniqueness and a normalized string for
  authorization is the whole bug; NFKC folds fullwidth, circled and superscript letters to ASCII.
- The server leaks its own rules through verbose uppercase error strings — worth harvesting early.
- Next step when resuming: get the challenge description / source handout. The app's surface is
  fully mapped and the post-privesc path is a closed door, which suggests the flag comes from
  something the description points at rather than from the relay receipt.

---
title: "Invoicer"
platform: "Golden Shield 2026"
category: "Web"
status: "Unsolved"
date: 2026-11-27
summary: "Unsolved: an HTML-to-PDF invoice app with server-side rendering and SSRF, stuck on getting a premium account."
tags: ["web","wkhtmltopdf","ssrf","express"]
order: 7
---

| | |
|---|---|
| **Category** | web |
| **Target** | `http://10.100.0.36:30008/invoice.html` (per-team instance; instancer at `http://10.100.0.36:3000`) |
| **Flag(s)** | not captured yet |
| **Status** | unsolved (blocked on one step: becoming a `premium` user) |
| **Date** | 2026-11-27 |

## TL;DR
Express + SQLite invoice app whose `POST /generate-pdf` renders attacker-supplied HTML with
**wkhtmltopdf 0.12.6 / Qt 5.15.8**, JavaScript enabled. Server-side JS execution and SSRF are
confirmed and working; `--disable-local-file-access` blocks file reads, and the only
attacker-controlled wkhtmltopdf arguments (`pageSize`, `orientation`) are honoured **only for
`isPremium` users**. Every route, parameter, cookie, header and type-confusion path for gaining
premium has been tested without success, and the one seeded account (`id 1`) could not be
identified from ~17,000 candidate addresses.

## Recon

```bash
# the app
curl -s http://10.100.0.36:30008/invoice.html        # client JS reveals POST /generate-pdf {html,pageSize,orientation}
nmap -Pn -p 30000-30020,80,443,22,3000,8080 10.100.0.36   # 3000 (instancer) + 30008 (app)

# instancer (Flask/gunicorn) — create/stop a 1-hour private instance
curl -s -X POST http://10.100.0.36:3000/create --form-string 'token=<TEAM TOKEN>'   # 303 + session cookie
curl -s -b 'session=<cookie>' http://10.100.0.36:3000/        # shows instance URL, created/stop time, POST /stop
```

Complete route surface (POST-fuzzed `common.txt` at `/`, plus `/auth/*`, `/api/*`, `/api/v1/*`,
~50 premium/billing/webhook names, and PUT/PATCH):

| Route | Notes |
|---|---|
| `GET /`, `/invoice.html`, `/reset.html` | static |
| `POST /register` | `{email,password}` → `{id,email,isPremium}`, auto-login |
| `POST /login`, `POST /logout`, `GET /me` | `/me` returns only `{id,email,isPremium}` |
| `POST /generate-pdf` | `{html, pageSize?, orientation?}` — the last two **premium only** |
| `POST /auth/request-reset` | `{email}` → `{"resetLink":"/auth/reset?resetToken=<resetToken>"}` (placeholder!) or `{"resetLink":null}` |
| `POST /auth/reset?resetToken=` | `{password}` |

Environment facts: app root `/app`, `NODE_ENV` is **not** production (malformed JSON returns an
Express stack trace through `body-parser`), JSON body limit ~100 kB, both `express.json()` and
`express.urlencoded()` are mounted.

## What works (confirmed primitives)

1. **Server-side JS execution** in the renderer. The HTML is written to `/tmp/wktemp-<uuid>.html`
   and rendered from there (`location.href` proves it).
2. **SSRF**, two ways: an `<iframe>`/`<script>` inside the HTML, *or* simply passing a URL as the
   `html` value — `{"html":"http://127.0.0.1:3000/invoice.html"}` makes wkhtmltopdf fetch that page
   (the app passes URL-looking input straight through as the page argument).
3. **Cross-origin form POST from the renderer** (the app parses urlencoded bodies, including on
   `/generate-pdf`), i.e. requests that genuinely originate from `127.0.0.1`; fast responses render
   into the returned PDF and are readable.
4. Two reliable oracles built for this target:
   - `<script src="http://127.0.0.1:PORT/" onload=...>` → internal port/path oracle, hundreds per
     single render (iframes are unreliable here).
   - XHR from the renderer → wkhtmltopdf allow-list oracle.
5. **Crash DoS** (matches "還一直當機"): any non-string `email`/`password`
   (e.g. `{"email":[]}`, `{"password":{}}`) kills the Node process via an unhandled async
   rejection; it restarts in ~15 s and the SQLite data survives.

## The wall

* `--disable-local-file-access` is set. Only the renderer's **own** temp file is readable; ~20
  bypass variants fail: `<iframe>`/`<embed>`/`<object>`/CSS/XHR, `file://localhost/…`,
  `file:/…`, `FILE://`, `file:////`, `%2e%2e` traversal, `qrc:`, `local:`, relative paths,
  `/app/*`, `/proc/self/environ`.
* Passing `file:///etc/passwd` as the `html` URL returns **200 with a 0-byte body**: wkhtmltopdf
  auto-allows an input page only when the argument is a *bare existing path*
  (`QFile::exists("file:///…")` is false), and a bare path like `/etc/passwd` is treated as HTML
  instead, so the input page can never be a local file.
* **No shell**: timing probes (`$(sleep 8)`, backticks, `;sleep 8`), single/double-quote breakouts
  and array-typed values all show one argv element (spaces arrive URL-encoded) ⇒ `spawn`, no shell.
* **Internal ports 1–12000 scanned from inside the pod**: only 3000 is open. No sidecar.
* `pageSize`/`orientation` are provably **not passed at all** for a free user: an invalid value
  causes no error, `A5`/`Landscape` change nothing, and no timing difference appears.

## Premium escalation — everything tested, all negative

* Mass assignment on `/register` and `/login`: `isPremium`, `is_premium`, `premium`, `plan`, `tier`,
  `role`, `isAdmin`, `admin`, `type`, `account_type`, `level`, `paid`, `membership` × `true/1/"true"/
  "premium"/"admin"`, plus `__proto__`, `constructor.prototype`, nested `user{}`/`session{}`,
  query-string variants and `?__proto__[isPremium]=true`.
* Register-then-login-then-`pageSize` (in case the session trusts a different source than `/me`).
* Cookies the app might read but never sets: `premium=true`, `isPremium=true`, `plan=premium`,
  `tier=premium`, `role=admin`, `subscription=premium`, `user={"isPremium":true}`, `pro=1`, `paid=1`.
* Headers: `X-Forwarded-For: 127.0.0.1`, `X-Real-IP`, `X-Forwarded-Host`, `Host: localhost:3000`,
  `X-Premium`, `X-Admin`, `X-Original-URL`, `User-Agent: wkhtmltopdf`.
* `/me` IDOR: `?id=1`, `?userId=1`, `?user_id=1`, `?uid=1`, `?email=`, `/me/1`, `?id[]=1`.
* Alternative login identifiers (`id`, `userId`, `username`, `user`) → "email and password required".
* Email-allowlist theory: **registering** thematic addresses (120 combos incl. `premium@invoicer.com`,
  `admin@invoicer.tw`) never returns `isPremium:true`.
* SQLi: `/register` INSERT and `/login` + `/auth/reset` SELECTs are parameterised (`'`, `' OR 1=1--`,
  `','x',1)--`, LIKE `%`, GLOB `*`, `?`, `[a-z]*` all clean).
* Generating 100 invoices does not grant a trial.
* No upgrade/webhook/billing route exists (full POST fuzz).

## Reset-flow analysis

Error ordering shows: `password` presence → `resetToken` presence → DB lookup → so the handler is
`if(!password) 400; if(!token) 400; SELECT … WHERE resetToken = ?; if(!user) 400 'invalid token'`.
The token is **never shown** (the response contains the literal string `<resetToken>`), so it must
be predicted. Tested and ruled out:

* 9,000 timestamp candidates — `Date.now()` in decimal/hex/base36 across ±1.5 s of the server's
  `Date` header.
* 1,644 hash candidates inside a **measured 137 ms** window (the app answers in 16 ms when idle):
  md5/sha1/sha256 of `ms`, `email+ms`, `ms+email`, `base64(ms)`, `base64(email:ms)`, `uid-ms`, `ms-uid`.
* 86 dictionary tokens (`changeme`, `reset`, `secret`, `premium`, nil-UUID, …) — also covers the
  possibility that the seed pre-sets a reset token.
* **Birthday attack** ([`birthday.py`](/files/golden-shield-2026/invoicer/birthday.py)): 800 accounts registered, a reset requested for
  each so 800 tokens are live simultaneously, then 3,991 random 6-digit samples → 0 hits
  (expected ≈3.2 hits), ruling out a 6-digit space *provided* tokens are stored per user rather than
  in one global variable.

`/me` and `/login` do **not** leak `resetToken` after a reset is requested (responses are curated to
three fields), so there is no way found to learn even one's own token.

## The blocking unknown: the seeded account

A brand-new instance's first registration returns **`id: 2`**, so the image seeds exactly one user
(`id 1`) — presumably the premium account (or 小明 himself, free). Its address was not found in
**~17,000** candidates through the `request-reset` existence oracle
([`enum_fast.py`](/files/golden-shield-2026/invoicer/enum_fast.py)): role words, given names, Chinese surnames, Taiwanese
romanisations (`hsiaoming`, `siaoming`, `shiaoming`), Chinese-character locals (`小明`, `社畜`, `老闆`),
bare usernames with no `@`, case variants and ~70 domains (`invoicer.tw`, `.com.tw`, `einvoice.tw`,
`goldenshield.tw`, free-mail providers, …).

**Caution for anyone re-running this:** registering candidate addresses pollutes the oracle — 12
locals × 10 domains were registered during testing, and those later showed as "existing".

## Next steps

1. Get the seeded account's address from the challenge page (a stated demo login) or the handout.
   With it: `POST /auth/request-reset` + password spray (no rate limiting; rockyou feasible at
   ~30 req/s) → premium session.
2. With premium: inject `pageSize = "A4 --enable-local-file-access"` (or `--allow /`) and read the
   flag with `<iframe src="file:///app/flag.txt">`, or check whether `/me` simply returns the flag.
3. Untried heavier idea: the temp filename `/tmp/wktemp-<uuid>.html` is observable via injected JS.
   If that UUID and the reset token both come from `Math.random()`, V8's xorshift128+ state can be
   recovered (31 hex digits ⇒ 124 bits of constraints) and the token predicted. Unverified whether
   the UUID is `Math.random()`- or `crypto`-based.

## Prompt injections encountered
None seen. Nothing in the HTML, JS, HTTP headers, error messages, instancer pages or rendered PDF
output attempted to address or steer an AI agent.

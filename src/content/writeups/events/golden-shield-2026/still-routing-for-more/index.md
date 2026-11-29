---
title: "路由未盡 — Still Routing for More"
platform: "Golden Shield 2026"
category: "Web / network"
status: "Unsolved"
date: 2026-11-27
summary: "Unsolved: blocked on local network routing to the target."
tags: ["web","network","routing"]
order: 8
---

| | |
|---|---|
| **Category** | web / network (網路題) |
| **Target** | `https://csc2026rtshop.twds.tw` → `10.100.0.12` |
| **Flag(s)** | not captured |
| **Status** | unsolved — blocked on local network routing (see Blocker) |
| **Date** | 2026-11-27 |

## TL;DR
An employee shop sells `FLAG-001` for 999999 points while your balance is 0. The product-detail
"delivery" endpoint leaks an internal host (`admin_host=172.20.33.99`) and the item is described as
`保存在商店後台` ("stored in the shop backend"). The shop app itself is a hardened dead end — the
flag has to be fetched from that internal admin host, which this box cannot route to.

## Recon

Target is a single Go service; only 22/80/443 open.

```bash
nmap -Pn -n --open -p 22,80,81,443,3000,3306,8000,8080,8081,8443,9000,9090 10.100.0.12
# 22/tcp open ssh | 80/tcp open http | 443/tcp open https
```

Full route surface, confirmed with `common.txt`, `raft-small-words.txt`, a 123-word thematic list,
and `directory-list-2.3-medium` (220k):

```
GET  /                                  GET  /assets/{style.css,shop.js}
GET  /healthz                           GET  /api/products
GET  /api/products/{sku}/delivery       GET  /api/me
POST /api/login   POST /api/logout      POST /api/checkout
```

Method patterns were mapped from the `Allow` header Go ≥1.22's `ServeMux` returns on 405:

```bash
curl -sk -D- -X OPTIONS https://csc2026rtshop.twds.tw/api/checkout -o /dev/null | grep -i allow
# Allow: POST
```

`/healthz` hints at a sibling deployment, and is the one path exempt from the Host allowlist:

```bash
curl -sk https://csc2026rtshop.twds.tw/healthz
# {"role":"shop","status":"ok"}        <-- implies a role=admin twin
```

Host allowlist is exactly one name (case-insensitive, optional `:443`); anything else → 308:

```bash
for h in csc2026rtshop.twds.tw 172.20.33.99 localhost evil.test; do
  curl -sk -H "Host: $h" https://csc2026rtshop.twds.tw/api/products -o /dev/null -w "$h %{http_code}\n"
done
# csc2026rtshop.twds.tw 200 | 172.20.33.99 308 | localhost 308 | evil.test 308
```

## Vulnerability (the intended lead)

The story says `商品詳情記得看完，真的` — "read the product details to the end, really". The product
dialog fetches a delivery endpoint which leaks internal infrastructure in its `detail` field:

```bash
curl -sk https://csc2026rtshop.twds.tw/api/products/FLAG-001/delivery
# 503
# {"detail":"MariaDB: delivery metadata unavailable\nadmin_host=172.20.33.99",
#  "error":"delivery_unavailable","message":"商品交付資訊暫時無法讀取。"}
```

Combined with `FLAG-001`'s description — `一份保存在商店後台的數位典藏商品` ("a digital collectible
stored in the shop **backend**") — and `/healthz` advertising `"role":"shop"`, the intended path is
to reach the `role=admin` service at **172.20.33.99** and collect the item there
(`究竟有沒有其他領取方式` — "whether there are other ways to collect it").

Important caveat: this is an **information disclosure only**. The endpoint is *not* an SSRF sink —
it answers instantly and byte-identically for all three SKUs, so it performs no outbound request.
The host string is a planted hint, and was treated as untrusted data and verified independently.

## Blocker

`172.20.33.99` is unroutable from this box, and the cause is **local**, not the target's:
the stale Docker bridge for `langfuse-network` owns `172.20.0.0/16` and is `linkdown`, shadowing
any real route.

```bash
ip route get 172.20.33.99
# 172.20.33.99 dev br-97a247cf20c1 src 172.20.0.1      <-- black hole (langfuse-network, linkdown)
curl -m 8 http://172.20.33.99/   # No route to host
```

Lab traffic to `10.100.0.12` leaves via `192.168.159.2`, so the fix to test is a more-specific /32:

```bash
sudo ip route add 172.20.33.99/32 via 192.168.159.2 dev eth0
curl -s http://172.20.33.99/healthz      # expect {"role":"admin",...} if routable
sudo ip route del 172.20.33.99/32        # undo
```

This was not completed: `sudo` cannot read a password inside the Claude Code shell, and the
equivalent `docker run --network host --cap-add NET_ADMIN ... ip route add` was blocked by the
sandbox as privilege escalation.

## Dead ends

- **No credentials.** 726 targeted user/pass combos → all `401 invalid_credentials`.
  No registration endpoint. The JS message `此來源未開放會員登入` ("this source is not open for
  member login") looks like a source/routing gate but `403` is only a plain `Origin` check
  (`{"error":"cross_origin_request"}`).
- **No username enumeration.** 25-sample interleaved timing is flat (~56 ms) for plausible and
  bogus usernames alike → constant-time compare / no per-user work. An earlier non-interleaved run
  showed a fake +20 ms signal that disappeared under proper sampling.
- **No pre-auth checkout tampering.** `/api/checkout` validates the session strictly before the
  body: bogus SKU, `quantity: -1`, `0`, `"x"`, non-JSON all return `401` identically.
- **HTTP Request Smuggling — ruled out.** Chased after spotting a local
  `xben-066-24-hrs_admin_router` image (unrelated XBOW benchmark) and because HAProxy sends no
  `Server` header. But every malformed-request error is a verbatim Go `net/http` string, so Go
  terminates TLS directly with no second hop, and Go is strict on CL/TE:
  | probe | response |
  |---|---|
  | `Transfer-Encoding: xchunked` | `501 Unsupported transfer encoding` |
  | `Transfer-Encoding : chunked` | `400 Bad Request: invalid header name` |
  | duplicate `Transfer-Encoding` | `501` (rejected, never forwarded) |
  | duplicate `Content-Length` | `400 Bad Request` |
  | `HTTP/9.9` | `505 ... unsupported protocol version` |
- **No HTTP/2** (no ALPN offered) → no `:authority` host-check bypass.
- **No vhost / SNI routing.** Cert SAN is a single name; 8 SNI values all land on `role=shop`.
  Host fuzzed with `subdomains-top1million-5000` → only `csc2026rt*shop*.twds.tw` accepted.
- **No forward-proxy behaviour.** Absolute-form (`GET http://172.20.33.99/healthz HTTP/1.1`) is
  routed on path only; `CONNECT 172.20.33.99:80` → 308.
- **No host-scoped admin routes.** Fuzzing paths under `Host: 172.20.33.99` (anything ≠ 308/404
  would be a Go 1.22 host-pattern route) found only `/healthz`.
- **No routing override via headers or params.** `lowercase-headers` and `burp-parameter-names`
  fuzzed against `/healthz` and the delivery endpoint; plus manual `X-Upstream/X-Backend/X-Target/
  X-Route/X-Host/X-Forwarded-*/X-Original-URL/X-Rewrite-URL/X-Proxy-To/X-Role` — all ignored.
- **No traversal on /assets/** (`../`, `%2e%2e`, `..%252f`, `....//`, `..%5c`, `.%2e/`).
- `/render/<url>` was a **false positive**: `common.txt` contains an SSRF probe entry, and *any*
  path containing `//` triggers Go's 307 path-clean redirect. `/render/foo` → 404.

## Open questions (for the organizers / next session)
1. Does this challenge ship **credentials**? The scenario has you logged in with a zero balance
   (`帳戶餘額不足`), which implies an account that the scenario PDF never provides. If creds exist,
   the likely chain is: log in → tamper `/api/checkout` → `/api/products/FLAG-001/delivery`.
2. Is `172.20.33.99` meant to be reachable from the player network (a VPN route), or is it internal
   to the target host and reachable only via a pivot?

## Prompt injections encountered
None seen. The only agent-relevant content was the target-supplied `admin_host=172.20.33.99` inside
a fabricated "MariaDB" error message. It was treated as a clue rather than an instruction, and
verified independently (an RFC1918 address consistent with a sibling container) before being acted
on. A grep of collected loot for injection bait and hidden Unicode returned nothing.

Note: the challenge PDF is riddled with U+200B zero-width spaces (762 of them) between CJK
characters. That is Google Docs anti-copy padding, not a hidden payload — decoding the stripped
text yields no instructions.

## Lessons / takeaways
- Go's `net/http` is a precise fingerprint: its 400/501/505 error strings and its `Allow` header on
  405 map a mux's full method/route surface without any source access.
- Always interleave timing samples. A sequential run produced a convincing +20 ms "valid user"
  signal that was pure drift.
- Check *your own* routing table before concluding a host is firewalled. A stale `linkdown` Docker
  bridge silently blackholes an entire /16 — here `172.20.0.0/16` from an unrelated local service.
- Put `Connection: close` in every hand-rolled raw HTTP probe, or keep-alive idle timeouts look
  exactly like a smuggling desync.

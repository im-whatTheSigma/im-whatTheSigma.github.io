---
title: "landcat007 — pcap forensics"
platform: "Golden Shield 2026"
category: "Forensics"
status: "Solved"
date: 2026-11-27
summary: "Solved: from a packet capture, repair the dropped malware sample, recover its key and replay its beacon."
tags: ["forensics","pcap","malware-analysis","xtea"]
order: 5
---

| | |
|---|---|
| **Category** | Forensics / malware RE (network capture) |
| **Target** | `phishing/dist/document-drop.pcap` (pcap only; TEST-NET IPs, self-contained) |
| **Flag format** | `CSC{...}` |
| **Flag** | `CSC{local_test_only_repair_reverse_replay}` |
| **Status** | ✅ SOLVED — repair PE → reverse XTEA key → replay forged beacon to live C2 → flag |
| **Date** | 2026-11-27 |

## ⚡ SOLVED — the key the earlier attempts missed
The previous sessions concluded `.rdata` was "stripped/zero-filled" and the XTEA key was
unrecoverable. **That was wrong.** `.rdata` is fully present in the carved file; only its PE
`PointerToRawData` field was zeroed by the defang. Set it back to `0x7c00` and the real config
**and** the keygen constants appear. The earlier attempts also mislabeled the fields — they used
`q3-benefits-2016` as the XTEA key (it is the *campaign*), so every forged beacon was rejected.

**Real XTEA key = `N1mbus!LabKey26!`**, produced at runtime by keygen `fcn.140007bd0`:
```
key[i] = ((i*0x01020304 + dword[0x14000a992]) ^ dword[0x14000a996 + 4*i]) & 0xffffffff   # i=0..3
```
Both constants live in `.rdata`, recovered once `PointerToRawData` is fixed.

Full one-shot solver: **`solve_full.py`** (repair → reverse → forge → replay → flag). Verified:
```
$ python3 -I solve_full.py agent_fixed.exe
XTEA key: N1mbus!LabKey26!
SERVER  : {"status":"ok","flag":"CSC{local_test_only_repair_reverse_replay}"}
```

### Forged beacon / live replay
Body = `NMB1`(4) + 8-byte CTR base (cleartext) + u16 len + `00 00` + XTEA-CTR ciphertext of
`{"campaign":"q3-benefits-2026","token":"LAB-TOKEN-7F31-TRAINING","host":"LAB-WORKSTATION"}`.
`POST /api/v2/collect/4f91c7b2` (vhost `b17e6c4a92fd.landc4t007.csc`) → server returns an `NMB1`
XTEA-CTR blob (CTR base in its own header) that decrypts to `{"status":"ok","flag":"CSC{...}"}`.
The flag text itself names the intended path: *repair · reverse · replay*.

---


## Challenge prompt (zh-TW)
"怎麼有人偷登了我的帳號…該不會是這個 landcat007 Pwn Solver 搞我吧! 快滲透進去他的服務，
幫我把這邪惡服務的提供者揪出來!" → *Someone hijacked my account; expose the provider of this
evil "landcat007 Pwn Solver" service.*

## TL;DR
A fake "landcat007 LLM Pwn Solver" site drops a trojanised **"Nimbus Secure Viewer" agent**
that steals a session token and beacons to a typosquat C2. The agent is downloaded in the pcap,
defanged (nulled MZ, `.rdata` stripped). Repairing the PE and reversing its config-decryptor
recovers the hidden C2 config, exposing the provider: **NimbusLab**.

## Recon
Victim `10.20.30.17` → `solver.landcat007.test` (`10.100.0.33`, HTTP). `portal.js` →
`GET /api/v1/bootstrap?challenge=heap-notes-64` (JSON) → downloads
`landcat007_Pwn_Solver_Agent.exe`. Then a lone DNS beacon to **`b17e6c4a92fd.landc4t007.csc`**
(typosquat `landc4t007`, TLD `.csc`) → same host `10.100.0.33`. Decoys blend in: fake Windows
Update `defender-delta.cab` (entropy-8.0 filler), TLS to login.microsoftonline.com /
settings-win (no certs), one malformed OCSP.

```bash
tshark -r document-drop.pcap --export-objects http,obj      # carve agent, js, json, cab
# agent exported as application/vnd.microsoft.portable-executable but 'file' => data
```

## Vulnerability / mechanism
Agent PE is **defanged**: first bytes `00 00` (not `MZ`), `e_lfanew` = 0x7fffffff, and `.rdata`
has `RawPointer=0` (zero-filled → C2 domain template + decryption key stripped). The real config
is appended as an **unmapped** blob so it can't run but can be recovered statically.

Config decryptor `fcn.140007b40` (mapped `.text`) is a rolling-XOR:
```
plain[i] = cipher[i] XOR ((k0 + i*inc) & 0xFF)
```
Embedded config magic **`NIMBCFG1`** @ VA `0x140009180` holds three rolling-XOR fields
(lengths `0x3f,0x17,0x10` in the header) with per-field (k0,inc).

## Exploitation
```bash
python3 - <<'PY'   # (full version: solve.py)
# fix PE header
d=bytearray(open('agent.bin','rb').read()); import struct
pe=d.find(b'PE\x00\x00'); d[0:2]=b'MZ'; d[0x3c:0x40]=struct.pack('<I',pe)
open('agent_fixed.exe','wb').write(d)
PY
python3 solve.py agent_fixed.exe
```
Recovered hidden C2 config:
```
C2 URL : http://b17e6c4a92fd.landc4t007.csc:8081/api/v2/collect/4f91c7b2   (k0=0x9c, inc=0x13)
TOKEN  : LAB-TOKEN-7F31-TRAINING                                           (k0=0xa7, inc=0x0d)
HOST   : q3-benefits-2026                                                  (k0=0x31, inc=0x17)
```
Agent identity strings (UTF-16/ascii): `Nimbus Secure Viewer` · path `/NimbusSecureViewer/3.7` ·
header `X-Nimbus-Agent: 3.7` · check-in `{"campaign":"%s","token":"%s","host":"%s"}` (POST) ·
steals `NimbusLab\session_token.txt`.

## Provider exposed
**NimbusLab**, product **"Nimbus Secure Viewer 3.7"**, fronted by the fake *landcat007 LLM Pwn
Solver*. Phishing site and C2 are the **same host** `10.100.0.33` (`solver.landcat007.test`
and `b17e6c4a92fd.landc4t007.csc`). Campaign collector id `4f91c7b2`.

## Flag (RESOLVED)
`CSC{local_test_only_repair_reverse_replay}` — obtained by the challenge's actual mechanism:
replaying a validly-encrypted beacon to the live C2 (`10.100.0.33:8081`). The earlier "no
literal CSC{} in artifacts" conclusion was correct *about the pcap* but missed that the flag is
served live once you forge a beacon the server can decrypt — which needs the XTEA key, which
needs the `.rdata` `PointerToRawData` repair the earlier attempts skipped.

## Prompt injections encountered
None. Swept all HTTP objects / HTML / JS / CSS / strings for AI-directed text and hidden
Unicode — clean.

## Dead ends
Fake `defender-delta.cab` = entropy-8.0 filler (decoy). TLS flows = real encrypted TLS, no keys.
Pre-NIMBCFG1 "ciphertext" = mingw-w64 math constant tables. Beacon label `b17e6c4a92fd`
= the C2 subdomain host id (MAC-like), not the flag.

## UPDATE — live C2 found & protocol reversed
`10.100.0.33:8081` is LIVE (`Server: LC7SolverEdge/2.1`). Only `POST /api/v2/collect/4f91c7b2`
exists (vhost `b17e6c4a92fd.landc4t007.csc`); everything else 404. It answers every malformed
body with `400 {"status":"rejected"}` (no differential feedback = blind oracle).

Reversed the agent's outbound beacon (`fcn.140007f00` → send path `fcn.140007d60`):
- Body = 16-byte header + XTEA-CTR ciphertext.
  - header: `NMB1`(4) + 8-byte CTR base `rsi` (sent in clear; rsi = (GetTickCount<<32)^PID^0x4E494D4255530000) + u16 len + `00 00`.
  - payload: `{"campaign":"%s","token":"%s","host":"%s"}` encrypted.
- Cipher (`fcn.140007c40`+`fcn.140007ce0`) = **XTEA**, delta 0x9E3779B9, 32 iters, in **CTR**:
  keystream_block = XTEA_enc(base+blockIdx, key); key = 16-byte host field = `q3-benefits-2026`.
- Verified XTEA matches the disassembly exactly; CTR block/counter/endianness confirmed.

### Blocker
Forged beacons (key `q3-benefits-2026`, token `LAB-TOKEN-7F31-TRAINING`, campaign `4f91c7b2`,
both key/ctr endianness, with/without JSON spaces) all still `rejected`. Because the oracle gives
no feedback, the remaining unknowns (exact XTEA key, the real `campaign` value, any MAC) can't be
brute-forced. Need: a captured sample beacon, the campaign name, or a server-side vuln. The
provider is already fully exposed regardless.

## UPDATE — live-service vuln hunt (per request)
Scanned `10.100.0.33`: ports **8080** (phishing front-end, same as pcap) and **8081** (C2) open;
both are a custom handler on **Python `http.server`** (`Server: LC7SolverEdge/2.1`; default 501 page).
- 8080: static allowlist only — `/` , `/static/style.css`, `/static/portal.js`, `/healthz`,
  `/api/v1/bootstrap?challenge=` (allowlist: only `heap-notes-64`), `/api/download/windows/<exact
  name>?channel&build&job` (serves agent only). No traversal (job/build/channel/filename all 404),
  no source/.git/flag files, no other platform dirs.
- 8081: `/healthz` + `POST /api/v2/collect/<campaign>` only. No other endpoints/campaigns/methods.
- **Beacon is unforgeable by design:** the XTEA key is generated by `fcn.140007bd0` from two
  `.rdata` constants (`dword[0x14000a992]`, table `@0x14000a980`) — and `.rdata` was stripped
  (RawPointer=0) when the sample was defanged. Those constants are not in the file, so the key
  can't be derived; every forged beacon → `{"status":"rejected"}` (blind, no feedback).

### Conclusion
The provider is fully exposed (**NimbusLab / Nimbus Secure Viewer**, C2 `…/api/v2/collect/4f91c7b2`,
token `LAB-TOKEN-7F31-TRAINING`). The literal `CSC{}` is gated behind key material that the
challenge deliberately removed from the distributed artifacts and behind a no-feedback oracle —
it is not recoverable from the pcap/binary alone, pointing to a missing piece (challenge-page
hint, intended-answer = provider identity, or a sample beacon) rather than a further exploit here.

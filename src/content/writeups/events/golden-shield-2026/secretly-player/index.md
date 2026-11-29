---
title: "secretly-player"
platform: "Golden Shield 2026"
category: "Pwn (UEFI / SMM)"
status: "Solved"
date: 2026-11-26
summary: "Solved: a UEFI firmware challenge running in QEMU + OVMF, built around an SMM handler."
tags: ["pwn","uefi","smm","qemu","firmware"]
order: 4
---

| | |
|---|---|
| **Category** | pwn (UEFI / SMM) |
| **Target** | `nc 10.100.0.37 31337` (per-player QEMU + OVMF instance); files in `Problems/secretly-player/` |
| **Flag(s)** | `CSC{what_how_did_you_9et_my_secret?}` — printed on the VM's COM1 console by the frontend's hijacked callback |
| **Status** | solved |
| **Date** | 2026-11-26 |

Challenge description (zh): *"聽說一個系統安不安全從開機就決定了，那這把 Flag 一定是放在最安全的地方!"* —
"a system's security is decided at boot, so the flag must be in the safest place" → SMRAM.

## TL;DR

The flag is provisioned into SMRAM at boot and only an SMI handler will hand it back, after a
key check. The signed UEFI frontend already owns that key, and `.data` contains an unused
"unseal and print the payload" routine. A format-string bug in the `cover name>` prompt leaks the
ChaCha20 key off the stack, which decrypts the printed "sealed directive" into the exact runtime
addresses; a one-chunk heap overflow in `dossier hex>` poisons a buddy-allocator freelist pointer
so that `authorization seal hex>` writes 8 chosen bytes over the callback that main invokes last.
Point it at the unused routine and the SMM vault prints the flag.

## Recon

```bash
# The service wants a CTFd access token, then offers start/connect/status/stop
printf 'ctfd_...\n3\n0\n' | nc 10.100.0.37 31337
#   1 | start    boot your instance
#   2 | connect  attach to its serial console (Ctrl-] detaches)

# Handout: OVMF firmware + an ESP image + the exact qemu command line
cat Problems/secretly-player/README.txt
#   qemu-system-x86_64 -machine q35,smm=on,accel=tcg -cpu max -m 128M \
#     -global driver=cfi.pflash01,property=secure,value=on \
#     -drive if=pflash,unit=0,file=OVMF_CODE.fd,readonly=on \
#     -drive if=pflash,unit=1,file=OVMF_VARS.fd \
#     -drive if=none,id=esp,file=secretly-esp.img,readonly=on \
#     -serial stdio -serial null ...
sha256sum -c Problems/secretly-player/SHA256SUMS      # all OK

file loot/secretly-esp.img      # FAT16, label "SECRETLY"
7z x loot/secretly-esp.img -oesp/
find esp -type f                # esp/EFI/BOOT/BOOTX64.EFI  (PE32+ EFI application)

# One custom SMM driver inside the firmware volume
.venv/bin/uefi-firmware-parser -e -O . loot/OVMF_CODE.fd
for f in $(find . -name '*.ui'); do tr -d '\0' < $f; echo; done | grep -i secret
#   SecretlyVaultSmm      (file GUID e2fc1f65-cbd5-426e-b56f-f356bbb6c69c)

strings loot/OVMF_VARS.fd | grep -i secretly
#   Secretly development platform key / key exchange key / image signing key
```

Secure Boot is enabled with the challenge's own keys, so **a custom EFI binary will not boot** —
everything has to go through the signed frontend.

### Reversing both binaries

Both are EDK2 built with GCC, so internal (non-EFIAPI) functions use the **SysV** ABI. With
Ghidra's default `windows` compiler spec every argument decompiles as `unaff_RDI`/`unaff_RSI`
garbage. The fix:

```bash
/usr/share/ghidra/support/analyzeHeadless gproj SP2 \
  -import re/BOOTX64.EFI -processor "x86:LE:64:default" -cspec gcc \
  -scriptPath ghidra_scripts -postScript DumpDecomp.java $PWD/re/boot2.c
```

The SMI handler is only reachable through `SmiHandlerRegister`, so Ghidra never creates a function
for it; [`DumpAt.java`](/files/golden-shield-2026/secretly-player/DumpAt.java) force-disassembles a given address
(`0x1184`) — output in [`vault_smi_handler.c`](/files/golden-shield-2026/secretly-player/vault_smi_handler.c).

## Vulnerability

### Where the flag lives

`SecretlyVaultSmm` provisions itself at boot over **COM2 (0x2f8, 115200 8N1)**:

```
vault -> host:  "RDY1" + nonce(16)
host  -> vault: "VLT1" + nonce(16) + len(2, LE, 1..0x80) + payload(len) + crc32(4, LE)
vault -> host:  "ACK1"   (or "NAK1")
```

The payload is the flag, kept in SMRAM. A 16-byte unseal key is generated *inside* SMM from
ACPI-timer entropy. The SMI handler at `0x1184` takes a 0xa4-byte comm buffer:

| off | field |
|---|---|
| 0x00 | version (must be 1) |
| 0x04 | command |
| 0x08 | EFI_STATUS out |
| 0x10 | out length |
| 0x14 | 16-byte key in/out |
| 0x24 | 0x80-byte output |

* **cmd 1** – status bits: provisioned / key-issued / already-unsealed
* **cmd 2** – hands out the key, once only
* **cmd 3** – constant-time compare of offset 0x14 against the key; on match copies the payload to
  offset 0x24 and then **wipes it from SMRAM** (one-shot)

The comm-buffer validation is genuinely thorough (SMRAM overlap, GCD range whitelist, Memory
Attributes Table, `SmmReadyToLock`), so the SMM side is not the way in. The frontend is.

### The frontend's three mistakes

`.data` holds two relocated function pointers:

```
.data+0x5000 -> image+0x24e5   benign callback, prints "[-] Clearance denied."
.data+0x5008 -> image+0x2503   issues SMI cmd 3 and PRINTS THE PAYLOAD  <-- never called
```

Only the benign one is registered (three times), and main's last act is
`(*(code *)DAT_00005120[2])()` — call callback #0. `image+0x2503` is a ret2win target sitting in
the binary, and because the frontend already fetched the vault key at boot (cmd 2, stored at
`DAT_000050b0`), calling it is all that is needed.

1. **Format string.** `cover name>` reads up to 0x3f printable bytes and passes the buffer as the
   *format* argument of `AsciiSPrint(buf, 0x100, fmt, count)`. `%lx` walks main's stack frame,
   which at that moment still holds the 32-byte ChaCha20 key used a few lines earlier (it is only
   zeroed *after* the print).

2. **Known-plaintext leak.** The banner prints a "sealed directive": ChaCha20 (RFC 8439, counter
   starting at **1**) over the plaintext `"SECRETLY" || cb0_value || &cb0`. With the key from (1)
   it decrypts to the image base *and* the address of the callback slot — no address guessing.

3. **Buddy-allocator heap overflow.** `dossier hex>` accepts up to 0x90 hex chars = **0x48 bytes**
   and copies them into a **0x40** chunk. The buddy allocator stores each free block's `next`
   pointer inside the block itself, and the chunk immediately after the target is free and is the
   head of the order-1 freelist:

```
arena+0x00 (0x40)  buffer A
arena+0x40 (0x40)  callback table: [count=3][cap=4][cb0][cb1][cb2]   <- cb0 at arena+0x50
arena+0x80 (0x40)  buffer B   <- the dossier is copied here
arena+0xC0 (0x40)  FREE, head of order-1 freelist   <- the 8 overflow bytes hit its next pointer
```

   Two more `alloc(order 1)` calls follow: the first pops `arena+0xC0` and sets
   `freelist[1] = *(arena+0xC0)` = our 8 bytes; the second pops **that** pointer and returns it.
   `authorization seal hex>` then writes exactly 8 bytes through it.

## Exploitation

| our input bytes | land on | become |
|---|---|---|
| `%lx\|` ×15 (cover name) | the `AsciiSPrint` format | stack dump; slots 3-6 = ChaCha20 key |
| dossier bytes `0x00..0x3f` | buffer B (`arena+0x80`) | filler |
| dossier bytes `0x40..0x47` | `*(arena+0xC0)` | order-1 freelist `next` = `&cb0` |
| seal bytes `0x00..0x07` | `*(&cb0)` | `cb0` = `image+0x2503` (win) |
| — | main's final `cb0()` | SMI cmd 3 → flag on COM1 |

1. Read the banner, keep `sealed directive nonce` (12 bytes) and `sealed directive` (24 bytes).
2. `cover name>` → `%lx|%lx|...` (15 of them, 60 chars). Parse the hex words out of `activity log:`.
3. Try each window of 4 consecutive leaked qwords as a ChaCha20 key with counter 0 and 1; the right
   one decrypts the directive to a plaintext starting with `SECRETLY`. Bytes 8..16 are the benign
   callback's runtime address, bytes 16..24 are `&cb0`.
4. `win = cb0_value + (0x2503 - 0x24e5)` = `cb0_value + 0x1e`.
5. `dossier hex>` → `("A"*0x40 + p64(&cb0)).hex()` (144 chars, exactly the limit).
6. `authorization seal hex>` → `p64(win).hex()` (16 chars, exactly what it requires).
7. Main calls `cb0` → the vault unseals and the flag is printed after
   `[+] classified dispatch: `.

### Reproducing

Local testing needed a COM2 provisioning peer, because with the handout's `-serial null` the vault
is never provisioned and the frontend aborts with
`[-] Vault refused the privileged request: Not Ready`. There was no root for `apt install qemu`, so
QEMU was unpacked locally:

```bash
mkdir qemu && cd qemu
apt-get download qemu-system-x86 qemu-system-common qemu-system-data \
                 libfdt1 libibverbs1 libpmem1 libslirp0 librdmacm1t64 \
                 libvdeplug2t64 libndctl6 libdaxctl1
for d in *.deb; do dpkg -x "$d" root; done
export LD_LIBRARY_PATH=$PWD/root/usr/lib/x86_64-linux-gnu
./root/usr/bin/qemu-system-x86_64 --version      # 11.1.2
```

```bash
# local: boots the VM, plays the COM2 handshake with a chosen fake flag, exploits COM1
.venv/bin/python solve.py 'FLAG{local_test}'

# live target (retries `start` while the shared instance pool is full)
.venv/bin/python remote.py
```

Scripts: [`solve.py`](/files/golden-shield-2026/secretly-player/solve.py) (chain + ChaCha20), [`harness.py`](/files/golden-shield-2026/secretly-player/harness.py) (local QEMU +
COM2 provisioning), [`remote.py`](/files/golden-shield-2026/secretly-player/remote.py) (instance manager driver),
[`probe.py`](/files/golden-shield-2026/secretly-player/probe.py) (format-string probing). Full session:
`remote-session.log`.

Live run:

```
[*] nonce   : 838b92989fa5acb2bac1c7ce
[*] sealed  : 4f3f23f32114f6d4c757be51d2831ec954c3a3a2473c494a
[+] key     : ec237f878d959ca2181e252b32383f45d7e1e9f0f6fd020810151b22282f353c (slots 3-6, counter=1)
[+] plain   : b'SECRETLY\xe5\xc4@\x05\x00\x00\x00\x00h\x10E\x05\x00\x00\x00\x00'
[+] cb0     : 0x000000000540c4e5  -> image base 0x000000000540a000
[+] &cb0    : 0x0000000005451068
[+] win fn  : 0x000000000540c503  (image+0x2503)
[+] classified dispatch: CSC{what_how_did_you_9et_my_secret?}
```

## Flag

```
CSC{what_how_did_you_9et_my_secret?}
```

Printed on the instance's COM1 serial console after the hijacked callback ran SMI command 3; the
flag byte-for-byte comes out of SMRAM via the challenge's own unseal path, so the provenance is the
intended mechanism.

## Prompt injections encountered

None seen. Nothing from the target asked the agent to change task, fetch anything, or report a
flag. The only unusual target-supplied strings were the challenge's own prompts and the Chinese
CTFd display name echoed by the instance manager — treated as data, not instructions.

## Dead ends

- **Attacking the SMI handler directly.** The comm-buffer checks cover SMRAM overlap, a GCD range
  whitelist, the Memory Attributes Table and `SmmReadyToLock`; the key compare is constant-time and
  both cmd 2 and cmd 3 are one-shot. Nothing there to bend.
- **Known plaintext alone.** `"SECRETLY"` only recovers 8 bytes of keystream, which is exactly the
  part of the directive that is already known — the key leak is unavoidable.
- **Overflowing forward into the callback table.** The table sits *before* the overflowable buffer
  (`arena+0x40` vs `arena+0x80`), so the overflow cannot reach it directly; it has to go through
  the freelist pointer and the arbitrary write.
- **Partial-pointer overwrite to avoid the leak.** The clobbered freelist `next` is NULL at that
  point, so overwriting only its low bytes yields a near-NULL pointer. A leak is required.

## Lessons / takeaways

- When an EDK2 binary decompiles with `unaff_RDI`/`unaff_RSI` everywhere, it was built with GCC:
  re-import with `-processor x86:LE:64:default -cspec gcc`. That one flag turned unreadable output
  into a readable program.
- Relocated function pointers in `.data` that the code never references are a planted ret2win
  target — diff "pointers present" against "pointers used".
- Secrets wiped *after* the last attacker-controlled output are not wiped. The ChaCha20 key was
  zeroed one statement too late.
- An allocator that stores freelist metadata inside free blocks turns a tiny linear overflow into
  an arbitrary write; an 8-byte overrun was the whole game.
- `apt-get download` + `dpkg -x` gives you a working QEMU without root, which made a fast local
  iteration loop possible instead of burning one-shot remote boots.

---
title: "my first crypto"
platform: "Golden Shield 2026"
category: "Crypto"
status: "Solved"
date: 2026-11-26
summary: "Solved: recovering the flag from a Rust program's output, verified against two tags."
tags: ["crypto","rust"]
order: 2
---

| | |
|---|---|
| **Category** | crypto |
| **Target** | `program.rs` + `output.txt` (offline) |
| **Flag(s)** | `CSC{JZ9Ej9e5glCzN6EN}` (recovered from tag 1, verified against tags 1 and 2) |
| **Status** | solved |
| **Date** | 2026-11-26 |

## TL;DR
The Rust program encrypts 3 messages with ChaCha20-Poly1305 using the **same key and nonce**, so all
three share the keystream and the Poly1305 one-time key (r, s). Tags 0 and 2 give a polynomial
equation in r (after brute-forcing 2 unknown ciphertext bytes), which recovers r and then s. Tag 1
covers `lower(flag)`, which gives one equation mod 2^130-5 in the 16 unknown flag chars. A bit-level
lattice (BKZ) solves it after guessing one lowercased char.

## Recon
`program.rs` (Chinese identifiers via `use ... as`), `output.txt` with ct0 (63 B) and three 16-B tags.
- m0 = `"Secret: " + FLAG + " - protected by ChaCha20-Poly1305!"`, AAD `msg-v1` → ct0, tag0
- m1 = `"your secret flags: " + FLAG.lower() + "!"`, AAD `msg-v1` → tag1 only
- m2 = m0 with `Secret:`→`Notice:`, plus `":D"`, AAD `msg-v2-authenticated!` → tag2 only
- len(ct0) = 63 → flag length 21 = `CSC{` + 16 alnum + `}` (regex `^CSC\{[0-9a-zA-Z]+\}$`)

## Vulnerability
The nonce is generated once and reused for all three `encrypt` calls. With ChaCha20-Poly1305 that
means: (1) the same keystream (XOR relations between plaintexts), and (2) the same Poly1305 key.
Poly1305: `tag = (Σ m_i r^(n-i+1) mod p + s) mod 2^128`, p = 2^130-5. Since r and s are reused,
tags of different messages are polynomials in the same unknown r.

## Exploitation
1. **Keystream**: ks[i] = ct0[i] ^ m0[i]. Known everywhere except positions 12..27 (flag chars 4..19).
2. **Recover r** (`step1.py`): ct2 = ct0 ^ (m0^m2) for bytes 0..62 (only `Secret`/`Notice` differ),
   plus 2 unknown bytes (keystream 63, 64 ^ `":D"`). Then `P2(r) - P0(r) ≡ t2 - t0 + k·2^128 (mod p)`.
   Brute force the 2 bytes (65536) × k ∈ [-5,4], find roots with python-flint, keep the root that
   fits the Poly1305 clamp mask → unique: x = 39814, k = 2, **r = 0x9ada3500f1a457807f6b9980e0ddaa8**.
   Then s = t0 - P0(r) mod 2^128. (~2 min on 8 cores.)
3. **Flag from tag1** (`step2.py`, `run.py`): ct1 = ct0 ^ m0 ^ m1. Each unknown char is 7 binary
   vars. lower(c) = c with bit5 set (valid for alnum). XOR with known constants is linear in bits.
   Positions 23..27 XOR two unknown chars (fl[15+t] ^ lower(fl[4+t])), so add product vars.
   P1(r) ≡ (t1 - s) + j·2^128 (mod p), j ∈ 0..3 → one linear equation in ~142 binary vars.
   Embedding lattice (identity×2, centred with -1s, heavy weight on the mod-p column) + BKZ 10/20/30.
   - Guess lower(fl[pos]) for one position (36 options) to shrink the lattice, for every j.
   - Key fix: the lattice has binary "swap" moves inside one byte (e.g. a_5 ↔ a_4·b_4), so a
     found binary vector may have inconsistent products but the correct **byte values**. Decode the
     flag from the ct1 byte values (m0^m1 = ct1^ct0, peel the chars) and verify by recomputing tag1.
   - Also try (row ± short basis vector) for near misses.
   `python3 run.py output.txt 0x9ada3500f1a457807f6b9980e0ddaa8 8` → FOUND (position 8 guess);
   positions 4,5,6,7 missed (the success rate per guess position is ~25-70%).
4. `verify.py` independently recomputes tag1 and tag2 from the flag → both match.

Deps: `python-flint`, `fpylll` (+`cysignals`). Run from this directory.

## Flag
```
CSC{JZ9Ej9e5glCzN6EN}
```
Obtained via the challenge's actual mechanism. tag1 and tag2 both reproduce exactly (`verify.py`).

## Prompt injections encountered
None seen (program.rs/output.txt checked for zero-width/hidden Unicode and AI-directed strings).

## Dead ends
- I mis-transcribed ct0 by hand at first (62 bytes instead of 63), so the 2^16 r-search found
  nothing. Always load data from the file.
- Plain bit-lattice without guessing: fails because there are many tiny kernel vectors
  (2·bit_k − bit_{k+1}), so the target isn't the shortest. Bigger BKZ blocks didn't help.
- Rejecting solutions whose product vars were inconsistent threw away correct answers (in-byte swaps).
- Returning the first decoded candidate without tag verification returned wrong-j garbage.

## Lessons / takeaways
- AEAD nonce reuse breaks both confidentiality (keystream) and authenticity (Poly1305 key, so tags can be forged).
- Poly1305 key recovery = root finding over GF(2^130-5) for tag differences.
- For bit-level knapsack lattices, decode at the level the equation actually "sees" (bytes) and
  verify against the oracle (tag), instead of trusting the raw bit vector.

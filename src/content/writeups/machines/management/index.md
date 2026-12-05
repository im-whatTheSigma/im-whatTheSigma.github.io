---
title: "Management"
platform: "HTB"
difficulty: "Easy"
os: "Linux"
date: 2026-12-03
summary: "OpenAM 16.0.5 on sso.management.htb falls to a pre-auth deserialization RCE (CVE-2026-33439); GLPI's database credentials and its glpicrypt.key decrypt the stored LDAP bind password to get onto owen, and a wildcard sudo rule on rdiff-backup lets repeated --restrict flags override the read-only restriction for root."
tags: ["openam","cve-2026-33439","deserialization","glpi","xchacha20-poly1305","rdiff-backup","sudo"]
order: 8
---

## User Flag
- Recon:
    - ![image](./img-01.png)
      <span class="caption">nmap shows SSH, nginx on 80/443 redirecting to management.htb, and LDAP on 4444/50389 with an sso.management.htb cert, so there's an identity stack behind this.</span>
- ![image](./img-02.png)
  <span class="caption">The landing page is a managed-IT company site, and the Client login button is what leads us to the SSO side.</span>
- Initial poking with the website and fuzzing results show that no matter the directory we try to fuzz, it always 200s back to the main page, so fuzzing is hard to do here
    - ![image](./img-03.png)
- There's a login page, and if we click it it reveals another site: `sso.management.htb`, adding it to `/etc/hosts`, and if we use Burp to see the traffic, we can see some interesting paths:
    - ![image](./img-04.png)
- Visiting some of them:
    - ![image](./img-05.png)
      <span class="caption">One of the OpenAM UI partials loads directly, and the URL leaks the exact build (v=16.0.5).</span>
- Seems useful, but another thing even more useful is the `v=16.0.5` after the URLs, where if we search for CVEs,
    - ![image](./img-06.png)
- Pre-auth RCE!, Searching in metasploit shows no exploit useful for this, so let's google for PoCs
    - https://github.com/infernosalex/CVE-2026-33439-Python-PoC
- Using it, we see we have gotten RCE for now
    - ![image](./img-07.png)
- Let's write a revshell 
    - ![image](./img-08.png)
    - ![image](./img-09.png)
- We should perform lateral movement now, can kind of know what's the path now, we move to -> Owen -> root
    - ![image](./img-10.png)
- Running `ps -ef --forest | less -S` we can see some useful info, particularly this:
    - ![image](./img-11.png)
- So there might be some db credentials lying somewhere, let's enumerate and try to find using `find / -name config* 2>/dev/null`
    - ![image](./img-12.png)
    - ![image](./img-13.png)
      <span class="caption">GLPI's DB config with the glpi MySQL credentials in plaintext, readable from our openam shell.</span>
- Yeah i think we found some useful stuff, login using `mysql -u glpi -p'<pwd>' -h 127.0.0.1`
    - ![image](./img-14.png)
- If we somehow remember that from the initial portscan there is `ldap`, we can try to search for creds for that, by `USE glpidb; -> SHOW tables; -> SELECT * FROM glpi_ldapauths;`
    - ![image](./img-15.png)
- If you are careful enough, you might see that this isn't some kind of hash! It's more of something like an encryption + base64 encoding?
- If we know it's encryption instead of hashing, we know we're still missing a key somewhere to decrypt it, if this is somehow related to `glpi`, maybe we can find that under `glpi` directory
    - ![image](./img-16.png)
- My instinct was correct. Now we just have to somehow know which encryption this is and reverse this to get the user password
- After some research, I found out that this is using `XChaCha20-Poly1305`, which encrypts:
    - ![image](./img-17.png)
    - ![image](./img-18.png)
- So we can write a script:
```php
php -r '$k=file_get_contents("/opt/glpi/config/glpicrypt.key");
$b=base64_decode("avrqW65aZWKzLAKWhPxZGn1eLj3yYAnwUp08mEazsJUWfI5cqbaP6vM12w0p/ykpmyO3Pw==");
$n=substr($b,0,24);
var_dump(sodium_crypto_aead_xchacha20poly1305_ietf_decrypt(substr($b,24),$n,$n,$k));'
```
- ![image](./img-19.png)
  <span class="caption">Decrypting the LDAP bind password with glpicrypt.key gives us a plaintext password.</span>
- ![image](./img-20.png)
  <span class="caption">That password gets us in as owen, and the user flag is ours.</span>

## Root Flag
- Check perms:
    - ![image](./img-21.png)
      <span class="caption">owen can run rdiff-backup as root without a password, and the trailing * means we control extra arguments.</span>
- Usually when `sudo -l` shows something we can run as root, it's most likely the PE way, and we also see the user can run the command `/usr/bin/rdiff-backup --server --restrict-path /opt/backup --restrict-mode read-only *` Note the * here, which let's us append anything after the command, so we must think of command injection right away. 
- What do we want to defeat here? The restrictions right?
    - reject any request touching a path outside `/opt/backup`
    - rejects write
    - Seems unbeatable!
- However, because rdiff-backup parses with Python's `argparse`, and this actually overwrites the first argument if a second same argument appears with different content, so we can actually defeat the above 2 restrictions by writing this: (rdiff-backup interprets locations in the format hostname::path, so the placeholder gets replaced by `/`, which is what we want -> this forces the server to write a backup unrestricted for /root)
```python
rdiff-backup \
  --remote-schema 'sudo /usr/bin/rdiff-backup --server --restrict-path /opt/backup --restrict-mode read-only --restrict-mode read-write --restrict-path {h}' \
  backup '/::/root' /tmp/loot
```


![image](./img-22.png)
<span class="caption">Machine solved.</span>

## Remediation

- **Patch OpenAM.** The foothold was pre-auth RCE through `jato.clientSession` deserialization ([CVE-2026-33439](https://nvd.nist.gov/vuln/detail/CVE-2026-33439)), affecting OpenAM <= 16.0.5 and fixed in 16.0.6. Upgrade, and don't leak the exact build in asset URLs (`?v=16.0.5`) — it made picking the CVE trivial. More generally, never deserialize client-controlled Java objects.
- **Keep service credentials away from other services.** The `openam` user could read GLPI's `config_db.php` with the `glpi` DB password in plaintext. Run each app as its own user, make config files readable only by that user (e.g. `0640 root:www-data`), and give the DB account only the privileges GLPI needs.
- **Protect the encryption key, not just the ciphertext.** The LDAP bind password in `glpi_ldapauths` was properly encrypted (XChaCha20-Poly1305), but `glpicrypt.key` sat right next to it and was readable by the same foothold user — so the encryption bought nothing. Lock the key down to the GLPI service account, or keep it in a secrets manager.
- **Don't reuse passwords, and use a dedicated LDAP bind account.** The decrypted bind password worked for the real user `owen`. Bind with a low-privileged service account with its own unique password, and rotate any credential that's been stored in an app.
- **No wildcards in sudo rules.** `owen` could run `rdiff-backup --server --restrict-path /opt/backup --restrict-mode read-only *` as root; the trailing `*` let extra arguments in, and since argparse keeps the *last* value of a repeated option, a second `--restrict-mode`/`--restrict-path` silently replaced the intended restrictions. Spell out the full command with no wildcard (or wrap it in a root-owned script that takes no arguments), and treat any backup tool run as root as equivalent to root.

### References

- [CVE-2026-33439 — OpenAM pre-auth RCE (NVD)](https://nvd.nist.gov/vuln/detail/CVE-2026-33439)
- [OWASP — Deserialization Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Deserialization_Cheat_Sheet.html)
- [MITRE ATT&CK T1552.001 — Credentials In Files](https://attack.mitre.org/techniques/T1552/001/)
- [MITRE ATT&CK T1548.003 — Sudo and Sudo Caching](https://attack.mitre.org/techniques/T1548/003/)

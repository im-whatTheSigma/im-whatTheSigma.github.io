---
title: "Management"
platform: "HTB"
difficulty: "Easy"
tags: []
order: 8
draft: true
pending: true
autosync: true
sourceHash: "9ae6d2c01cdcad47"
---

## User Flag
- Recon:
    - ![image](./img-01.png)
- ![image](./img-02.png)
- Initial poking with the website and fuzzing results show that no matter the directory we try to fuzz, it always 200s back to the main page, so fuzzing is hard to do here
    - ![image](./img-03.png)
- There's a login page, and if we click it it reveals another site: `sso.management.htb`, adding it to `/etc/hosts`, and if we use Burp to see the traffic, we can see some interesting paths:
    - ![image](./img-04.png)
- Visiting some of them:
    - ![image](./img-05.png)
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
- ![image](./img-20.png)

## Root Flag
- Check perms:
    - ![image](./img-21.png)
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

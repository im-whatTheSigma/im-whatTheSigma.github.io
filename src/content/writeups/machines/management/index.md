---
title: "Management"
platform: "HTB"
difficulty: "Easy"
summary: "OpenAM 16.0.5 on sso.management.htb falls to a pre-auth RCE (CVE-2026-33439) for a reverse shell. Lateral movement and root not written yet."
tags: []
order: 8
draft: true
autosync: true
sourceHash: "c9ebe8a70dc7fedb"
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
- We should perform lateral movement now
-

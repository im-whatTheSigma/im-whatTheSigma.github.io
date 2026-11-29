import json, time, urllib.request, urllib.error, http.cookiejar
B="http://10.100.0.34:30008"
def sess():
    cj=http.cookiejar.CookieJar()
    return urllib.request.build_opener(urllib.request.HTTPCookieProcessor(cj))
def req(op,path,data=None,method=None,to=4):
    body=None; hdr={}
    if data is not None:
        body=json.dumps(data).encode(); hdr["Content-Type"]="application/json"
    r=urllib.request.Request(B+path,data=body,headers=hdr,method=method or ("POST" if data is not None else "GET"))
    try:
        with op.open(r,timeout=to) as f: return f.status,f.read().decode("utf-8","replace"),dict(f.headers)
    except urllib.error.HTTPError as e:
        try: return e.code,e.read().decode("utf-8","replace"),dict(e.headers)
        except Exception: return e.code,"",{}
    except Exception as e: return 0,str(e),{}
FW="ＳＹＳＯＰ"; OK="Hello, {{ name }}!"
def waitup(limit=600):
    t=time.time()
    while time.time()-t<limit:
        o=sess(); s,_,_=req(o,"/api/whoami",to=3)
        if s: return True
        time.sleep(0.5)
    return False
def priv():
    op=sess(); s,t,_=req(op,"/api/connect",{"user_id":FW})
    return op,(s,t)
def relay(op, subject, body, tries=28):
    s,t,_=req(op,"/api/posts",{"subject":subject,"body":body})
    if s!=201: return None,f"create {s} {t[:60]}"
    pid=json.loads(t)["id"]
    rs,rt,_=req(op,f"/api/posts/{pid}/post",{})
    if rs!=202: return None,f"relay {rs} {rt[:60]}"
    for _ in range(tries):
        time.sleep(0.12)
        s,t,_=req(op,f"/api/posts/{pid}")
        if s!=200: continue
        d=json.loads(t)
        if d["status"]!="queued": return d,None
    return None,"timeout"

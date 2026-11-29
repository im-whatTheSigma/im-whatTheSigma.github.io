#!/usr/bin/env python3
"""Drive the exploit against the live Secretly Instance Manager."""
import socket
import sys
import time

from solve import exploit

HOST, PORT = "10.100.0.37", 31337
TOKEN = "ctfd_9229de6dc128c668ca471eb6fcafb3ad0fac51788c75703cc4162375611cf9aa"


class Remote:
    """Same minimal API as harness.Target, over the instance manager."""

    def __init__(self, log=None):
        self.sock = socket.create_connection((HOST, PORT), timeout=120)
        self.sock.settimeout(120)
        self.buf = b""
        self.eol = b"\n"
        self.logf = open(log, "wb") if log else None
        self.read_until("CTFd access token> ")
        self.sendline(TOKEN)
        self.read_until("secretly> ")
        self.start()
        self.sendline("2")                      # attach serial console
        time.sleep(1.0)
        self.eol = b"\r"                        # the frontend reads CR

    def start(self, tries=240, delay=15.0):
        """Boot our instance, waiting out the shared capacity limit."""
        for n in range(tries):
            self.sendline("1")
            resp = self.read_until("secretly> ").decode("latin1")
            if "capacity" not in resp and "[-]" not in resp:
                print("[+] instance started: %s" % resp.strip().replace("\n", " "))
                return
            if n % 4 == 0:
                print("[.] capacity full, waiting (%ds elapsed)" % int(n * delay))
            time.sleep(delay)
        raise RuntimeError("could not start an instance")

    def _recv(self):
        chunk = self.sock.recv(4096)
        if not chunk:
            raise EOFError("manager closed, have:\n%s" % self.buf.decode("latin1"))
        self.buf += chunk
        if self.logf:
            self.logf.write(chunk)
            self.logf.flush()

    def read_until(self, token, timeout=180.0):
        token = token if isinstance(token, bytes) else token.encode()
        end = time.time() + timeout
        while token not in self.buf:
            if time.time() > end:
                raise TimeoutError("waiting for %r, have:\n%s"
                                   % (token, self.buf.decode("latin1")))
            try:
                self._recv()
            except socket.timeout:
                continue
        i = self.buf.index(token) + len(token)
        out, self.buf = self.buf[:i], self.buf[i:]
        return out

    def drain(self, seconds=6.0):
        end = time.time() + seconds
        while time.time() < end:
            try:
                self._recv()
            except socket.timeout:
                continue
            except EOFError:
                break
        out, self.buf = self.buf, b""
        return out

    def sendline(self, data):
        data = data if isinstance(data, bytes) else data.encode()
        self.sock.sendall(data + self.eol)

    def stop(self):
        try:
            self.sock.sendall(b"\x1d")          # Ctrl-] detaches the console
            self.eol = b"\n"
            time.sleep(0.5)
            self.sendline("4")                  # stop instance
            time.sleep(0.5)
            self.sendline("0")
        except OSError:
            pass
        if self.logf:
            self.logf.close()
        self.sock.close()


if __name__ == "__main__":
    t = Remote(log="loot/remote.log")
    try:
        print(exploit(t))
    except Exception as exc:
        print("!! %s: %s" % (type(exc).__name__, exc))
        print("---- tail ----")
        print(t.buf.decode("latin1")[-3000:])
        sys.exit(1)
    finally:
        t.stop()

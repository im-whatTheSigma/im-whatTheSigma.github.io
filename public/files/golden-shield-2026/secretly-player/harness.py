#!/usr/bin/env python3
"""Local test harness for the Secretly / SMM Vault challenge.

Boots the provided OVMF + ESP image under QEMU, plays the COM2 provisioning
handshake that the SecretlyVaultSmm SMM driver expects (so the vault gets a
payload + key), and exposes COM1 (the frontend console) as a simple socket.
"""
import os
import shutil
import socket
import struct
import subprocess
import sys
import time
import zlib

BASE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(BASE, "loot")
QEMU = os.path.join(BASE, "qemu", "root", "usr", "bin", "qemu-system-x86_64")
QLIB = os.path.join(BASE, "qemu", "root", "usr", "lib", "x86_64-linux-gnu")
QSHARE = os.path.join(BASE, "qemu", "root", "usr", "share", "qemu")

RDY = b"RDY1"
VLT = b"VLT1"


def connect(port, timeout=30.0):
    end = time.time() + timeout
    while time.time() < end:
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=5)
            s.settimeout(timeout)
            return s
        except OSError:
            time.sleep(0.05)
    raise RuntimeError("could not connect to port %d" % port)


def recvn(sock, n, timeout=30.0):
    buf = b""
    end = time.time() + timeout
    while len(buf) < n:
        if time.time() > end:
            raise TimeoutError("wanted %d bytes, got %d: %r" % (n, len(buf), buf))
        try:
            chunk = sock.recv(n - len(buf))
        except socket.timeout:
            continue
        if not chunk:
            raise EOFError("serial closed with %r" % buf)
        buf += chunk
    return buf


class Target:
    """A booted instance: .com1 is the frontend console socket."""

    def __init__(self, flag=b"FLAG{local_test_flag_0001}", p1=5555, p2=5556, log=None):
        self.flag = flag
        self.run = os.path.join(BASE, "run")
        os.makedirs(self.run, exist_ok=True)
        # VARS is written by the firmware; keep the pristine copy intact.
        shutil.copy(os.path.join(SRC, "OVMF_VARS.fd"), os.path.join(self.run, "VARS.fd"))
        env = dict(os.environ, LD_LIBRARY_PATH=QLIB)
        cmd = [
            QEMU, "-L", QSHARE,
            "-nodefaults", "-no-user-config",
            "-machine", "q35,smm=on,accel=tcg",
            "-cpu", "max", "-smp", "1", "-m", "128M",
            "-global", "driver=cfi.pflash01,property=secure,value=on",
            "-global", "ICH9-LPC.disable_s3=1",
            "-drive", "if=pflash,format=raw,unit=0,file=%s,readonly=on" % os.path.join(SRC, "OVMF_CODE.fd"),
            "-drive", "if=pflash,format=raw,unit=1,file=%s" % os.path.join(self.run, "VARS.fd"),
            "-drive", "if=none,format=raw,id=esp,file=%s,readonly=on" % os.path.join(SRC, "secretly-esp.img"),
            "-device", "virtio-blk-pci,drive=esp",
            "-boot", "order=c,menu=off,strict=on",
            "-display", "none", "-monitor", "none", "-nic", "none", "-no-reboot",
            # COM1 = frontend console, COM2 = vault provisioning channel
            "-chardev", "socket,id=c1,host=127.0.0.1,port=%d,server=on,wait=off" % p1,
            "-chardev", "socket,id=c2,host=127.0.0.1,port=%d,server=on,wait=off" % p2,
            "-serial", "chardev:c1",
            "-serial", "chardev:c2",
        ]
        self.logf = open(log, "wb") if log else None
        self.proc = subprocess.Popen(cmd, env=env, stdout=subprocess.DEVNULL,
                                     stderr=subprocess.PIPE)
        self.com1 = connect(p1)
        self.com2 = connect(p2)
        self.buf = b""
        self._provision()

    def _provision(self):
        hdr = recvn(self.com2, 4, 60)
        if hdr != RDY:
            raise RuntimeError("bad vault hello: %r" % hdr)
        nonce = recvn(self.com2, 16, 60)
        payload = self.flag
        assert 1 <= len(payload) <= 0x80
        msg = VLT + nonce + struct.pack("<H", len(payload)) + payload
        msg += struct.pack("<I", zlib.crc32(payload) & 0xFFFFFFFF)
        self.com2.sendall(msg)
        ack = recvn(self.com2, 4, 60)
        if ack != b"ACK1":
            raise RuntimeError("vault refused provisioning: %r" % ack)

    # ---- COM1 helpers ----
    def read_until(self, token, timeout=60.0):
        token = token if isinstance(token, bytes) else token.encode()
        end = time.time() + timeout
        while token not in self.buf:
            if time.time() > end:
                raise TimeoutError("waiting for %r, have:\n%s"
                                   % (token, self.buf.decode("latin1")))
            try:
                chunk = self.com1.recv(4096)
            except socket.timeout:
                continue
            if not chunk:
                raise EOFError("com1 closed, have:\n%s" % self.buf.decode("latin1"))
            self.buf += chunk
            if self.logf:
                self.logf.write(chunk)
                self.logf.flush()
        i = self.buf.index(token) + len(token)
        out, self.buf = self.buf[:i], self.buf[i:]
        return out

    def drain(self, seconds=2.0):
        end = time.time() + seconds
        while time.time() < end:
            try:
                chunk = self.com1.recv(4096)
            except socket.timeout:
                continue
            if not chunk:
                break
            self.buf += chunk
            if self.logf:
                self.logf.write(chunk)
        out, self.buf = self.buf, b""
        return out

    def sendline(self, data):
        data = data if isinstance(data, bytes) else data.encode()
        self.com1.sendall(data + b"\r")

    def close(self):
        for s in (self.com1, self.com2):
            try:
                s.close()
            except OSError:
                pass
        try:
            self.proc.terminate()
            self.proc.wait(5)
        except Exception:
            self.proc.kill()
        if self.logf:
            self.logf.close()


if __name__ == "__main__":
    t = Target(log=os.path.join(BASE, "run", "com1.log"))
    try:
        print(t.read_until("cover name> ").decode("latin1"))
        t.sendline(sys.argv[1] if len(sys.argv) > 1 else "hello")
        print(t.read_until("dossier hex> ").decode("latin1"))
        t.sendline("41" * 8)
        print(t.read_until("authorization seal hex> ").decode("latin1"))
        t.sendline("00" * 16)
        print(t.drain(3).decode("latin1"))
    finally:
        t.close()

#!/usr/bin/env python3
"""Drive the actual native serial shell, validate each command, retain evidence."""
import argparse
import os
import re
import selectors
import shlex
import subprocess
import time
from pathlib import Path

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--qemu", required=True)
    p.add_argument("--kernel", required=True)
    p.add_argument("--log", required=True)
    p.add_argument("--timeout", type=int, default=45)
    p.add_argument("--memory", default="128M")
    a = p.parse_args()
    cmd = shlex.split(a.qemu) + ["-kernel", a.kernel, "-m", a.memory,
        "-display", "none", "-serial", "stdio", "-monitor", "none",
        "-no-reboot", "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04"]
    proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, bufsize=0)
    sel = selectors.DefaultSelector()
    sel.register(proc.stdout, selectors.EVENT_READ)
    log = bytearray()
    cursor = 0
    deadline = time.monotonic()+a.timeout
    error = None
    def receive():
        remaining = deadline-time.monotonic()
        if remaining <= 0 or not sel.select(remaining):
            raise RuntimeError("serial verification timed out")
        data = os.read(proc.stdout.fileno(), 4096)
        log.extend(data)
        return data
    def until(marker):
        nonlocal cursor
        while True:
            pos = log.find(marker,cursor)
            if pos >= 0:
                end = pos+len(marker)
                answer = bytes(log[cursor:end])
                cursor = end
                return answer
            if not receive():raise RuntimeError("guest exited before expected prompt")
    def command(line, *expected, exact=()):
        proc.stdin.write(line.encode()+b"\n")
        proc.stdin.flush()
        answer = until(b"osmosis> ")
        for marker in expected:
            if marker not in answer:
                raise RuntimeError(f"{line!r}: missing {marker!r}")
        for marker in exact:
            if marker not in answer.splitlines():
                raise RuntimeError(f"{line!r}: missing exact output line {marker!r}")
    try:
        boot = until(b"osmosis> ")
        if b"heap: aligned allocation, split/coalesce, multipage and reclaim PASS" not in boot:raise RuntimeError("heap test marker missing")
        if b"OS/mosis native userspace shell" not in boot:raise RuntimeError("shell marker missing")
        command("help",b"Commands:",b"mist")
        command("man -c mist",b"MIST(1)",b"Mercedes-Benz",b"status 0")
        command("man missing",b"no manual entry",b"status 1")
        command("more /init/hello.txt",b"hello from initramfs",b"status 0")
        proc.stdin.write(b"man mist\n");proc.stdin.flush()
        until(b"(END)")
        proc.stdin.write(b"q\n");proc.stdin.flush()
        until(b"osmosis> ")
        command("vi -h",b"usage: vi",b"status 0")
        command("man -c vi",b"VI(1)",b"read-only filesystem")
        proc.stdin.write(b"vi /init/hello.txt\n");proc.stdin.flush()
        until(b"vi> ")
        for line,prompt in [(b"i",b"-- INSERT -- > "),(b"test edit",b"-- INSERT -- > "),(b".",b"vi> ")]:
            proc.stdin.write(line+b"\n");proc.stdin.flush()
            until(prompt)
        proc.stdin.write(b":p\n");proc.stdin.flush()
        assert b"test edit" in until(b"vi> ")
        proc.stdin.write(b":w\n");proc.stdin.flush()
        assert b"read-only filesystem" in until(b"vi> ")
        proc.stdin.write(b":q\n");proc.stdin.flush()
        assert b"unsaved changes" in until(b"vi> ")
        proc.stdin.write(b":q!\n");proc.stdin.flush()
        assert b"status 0" in until(b"osmosis> ")
        command("mist -h",b"usage: mist",b"status 0")
        command("mist -4 -r -t -e -n 2 -x 127",b"Auf Wiedersehen, du Arschloch!",b"Goodbye, asshole!",b"status 127")
        command("status",exact=(b"127",))
        command("mist -n 0",b"invalid option",b"status 2")
        command("mist -l",b"Mist!",b"Fick dich!",b"status 0")
        command("pwd",exact=(b"/",))
        command("cd /init")
        command("pwd",exact=(b"/init",))
        command("head hello.txt",b"status 0",exact=(b"hello from initramfs",))
        command("posixprobe alpha beta",b"status 0",b"EXEC ARGV/ENV PASS",exact=(b"POSIX subset PASS",))
        command("pwd",exact=(b"/init",))
        command("cd hello.txt",b"cd: -20")
        command("cd missing/..",b"cd: -2")
        command("pwd",exact=(b"/init",))
        command("cd ../bin")
        command("./echo relative-executable",b"status 0",exact=(b"relative-executable",))
        command("cd ../../..")
        command("pwd",exact=(b"/",))
        command("posixprobe alpha beta",b"status 0",b"EXEC ARGV/ENV PASS",exact=(b"POSIX subset PASS",))
        command("head /init/hello.txt",b"status 0",exact=(b"hello from initramfs",))
        command("head /missing",b"status 1")
        command("uname",b"status 0",exact=(b"OS/mosis native x86-64",))
        command("wc /init/hello.txt",b"status 0",exact=(b"1 3 21",))
        command("wc /missing",b"wc: open failed -2",b"status 1")
        command("pid",b"status 0")
        command("uptime",b"ticks (approximately ",b"status 0")
        command("/bin/echo absolute-path",b"status 0",exact=(b"absolute-path",))
        command("/test/bad-elf",b"cannot launch /test/bad-elf: -8")
        command("status",exact=(b"-8",))
        command("/bin/nonexistent",b"cannot launch /bin/nonexistent: -2")
        command("status",exact=(b"-2",))
        command("ls",b"/bin/shell",b"/bin/cat",b"/bin/wc",b"/bin/uname",b"/bin/pid",b"/init/hello.txt",b"status 0")
        command("cat /init/hello.txt",b"hello from initramfs\r\n",b"status 0")
        command("echo actual ring-3 utility",b"status 0",exact=(b"actual ring-3 utility",))
        command("run /bin/echo native argument",b"status 0",exact=(b"native argument",))
        command("doesnotexist",b"cannot launch /bin/doesnotexist: -2")
        command("cat /missing",b"cat: open failed -2",b"status 1")
        command("selftest",b"SELFTEST PASS",b"seek and timer ABI PASS",b"task table exhaustion and reuse PASS",b"status 0")
        command("selftest",b"SELFTEST PASS",b"seek and timer ABI PASS",b"task table exhaustion and reuse PASS",b"status 0")
        command("echo survived child faults",b"status 0",exact=(b"survived child faults",))
        proc.stdin.write(b"exit\n");proc.stdin.flush()
        while receive():pass
        status=proc.wait(timeout=max(1,deadline-time.monotonic()))
        text=bytes(log)
        start=re.search(rb"PMM64 free pages: (\d+)",text)
        end=re.search(rb"free pages after reap=(\d+)",text)
        counts=re.search(rb"normal exits=(\d+) user faults=(\d+) timer switches=(\d+)",text)
        probes = (
            rb"user trap PID \d+ vector 14 at 0x0000000000100000 error 0x0000000000000005",
            rb"user trap PID \d+ vector 14 at 0x00000000401fb000 error 0x0000000000000004",
            rb"user trap PID \d+ vector 14 at 0x00000000401f[0-9a-f]{4} error 0x0000000000000015",
            rb"user trap PID \d+ vector 14 at 0x0000000040000000 error 0x0000000000000007",
            rb"user trap PID \d+ vector 6\r?\n",
        )
        if (status!=33 or b"OSMOSIS64 PASS" not in text or b"SELFTEST FAIL" in text
            or any(len(re.findall(pattern,text))!=2 for pattern in probes)
            or text.count(b"orphan child completed\r\n")!=2
            or not start or not end or start[1]!=end[1] or not counts
            or int(counts[2])!=10 or int(counts[3])<1):
            raise RuntimeError(f"final verification failed: QEMU status {status}")
    except (RuntimeError,AssertionError,OSError,subprocess.TimeoutExpired) as exc:
        error=exc
        if proc.poll() is None:proc.terminate()
        try:proc.wait(timeout=2)
        except subprocess.TimeoutExpired:proc.kill();proc.wait()
        log.extend(proc.stdout.read() or b"")
    finally:
        sel.close()
        Path(a.log).parent.mkdir(parents=True,exist_ok=True)
        Path(a.log).write_bytes(log)
        print(log.decode(errors="replace"))
        print(f"Emulator exit: {proc.returncode}; serial log: {a.log}")
    if error:raise SystemExit(f"FAIL: {error}")
    print("PASS: interactive shell, independent utilities, repeated process tests and complete reclamation")

if __name__=="__main__":
    main()

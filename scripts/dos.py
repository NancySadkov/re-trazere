#!/usr/bin/env python3
"""Run DOS commands headless in the modded DOSBox-X (no window, no sound).

  from dos import run
  run(work_dir, ["bcc -c a.c > a.log"], wait=300)      # C: = work_dir, D: = compiler/BC20
Each call gets its own emulator, so calls may run in parallel on different directories."""
import os, subprocess, sys, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMU = os.path.join(ROOT, "emulator", "dosbox-x-mod.exe")
BC = os.path.join(ROOT, "compiler", "BC20")


def run(work, cmds, wait=300, tag="job"):
    work = os.path.abspath(work)
    flag = os.path.join(work, tag + ".flg")
    if os.path.exists(flag): os.remove(flag)
    bat = ["@echo off", "set PATH=D:\\BIN", "set INCLUDE=D:\\INCLUDE"] + list(cmds) + ["echo done > %s.flg" % tag]
    with open(os.path.join(work, tag + ".bat"), "w", newline="\r\n") as f: f.write("\n".join(bat) + "\n")
    conf = os.path.join(work, tag + ".cnf")
    with open(conf, "w", newline="\r\n") as f:
        f.write("[sdl]\noutput = surface\n[dosbox]\nmachine = svga_s3\nmemsize = 16\nfastbioslogo = true\nquit warning = false\n"
                "[cpu]\ncore = normal\ncputype = 386\ncycles = max\n[mixer]\nnosound = true\n[autoexec]\n"
                "mount c \"%s\"\nmount d \"%s\"\nc:\ncall %s.bat\n" % (work, BC, tag))
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    env.pop("HARNPORT", None)
    p = subprocess.Popen([EMU, "-noconsole", "-conf", conf], cwd=os.path.dirname(EMU), env=env,
                         creationflags=0x08000000 if os.name == "nt" else 0,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    end = time.time() + wait
    ok = False
    try:
        while time.time() < end and p.poll() is None:
            if os.path.exists(flag): ok = True; time.sleep(0.2); break
            time.sleep(0.1)
    finally:
        p.terminate()
        try: p.wait(5)
        except Exception: p.kill()
    return ok


if __name__ == "__main__":
    sys.exit(0 if run(sys.argv[1], sys.argv[2:]) else 1)

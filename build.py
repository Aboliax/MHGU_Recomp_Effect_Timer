#!/usr/bin/env python3
"""Builds the plugin and the release zip into out/. Needs: pip install ziglang==0.16.0"""
import os, shutil, subprocess, sys, zipfile

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, 'src')
OUT = os.path.join(ROOT, 'out')
REL = 'mods/effect-timer/romfs/nativeNX/plugins/effect_timer.nro'
CFLAGS = ('-target arm-linux-gnueabihf -mcpu=cortex_a9-neon -marm -mfloat-abi=hard -mfpu=vfpv3-d16 -O2 -fPIC '
          '-fvisibility=hidden -ffreestanding -fno-vectorize -fno-slp-vectorize -fno-stack-protector '
          '-fno-unwind-tables -fno-asynchronous-unwind-tables -nostdlib -shared -Wl,-T,link.ld '
          '-Wl,--hash-style=sysv -Wl,--allow-shlib-undefined -Wl,-z,norelro -Wl,--strip-debug -Wall -Wno-unused-parameter').split()

os.makedirs(OUT, exist_ok=True)
elf, nro = os.path.join(OUT, 'effect_timer.elf'), os.path.join(OUT, 'effect_timer.nro')
subprocess.run([sys.executable, '-m', 'ziglang', 'cc'] + CFLAGS + ['-o', elf, 'effect_timer.c', 'hdr.S'], cwd=SRC, check=True)
subprocess.run([sys.executable, os.path.join(SRC, 'mknro.py'), elf, nro], check=True)
dst = os.path.join(OUT, *REL.split('/'))
os.makedirs(os.path.dirname(dst), exist_ok=True)
shutil.copyfile(nro, dst)
shutil.copyfile(os.path.join(ROOT, 'manifest.json'), os.path.join(OUT, 'mods', 'effect-timer', 'manifest.json'))
with zipfile.ZipFile(os.path.join(OUT, 'MHGU-Effect-Timer.zip'), 'w', zipfile.ZIP_DEFLATED) as z:
    z.write(nro, REL)
    z.write(os.path.join(ROOT, 'manifest.json'), 'mods/effect-timer/manifest.json')   # for the mod registry
print('out/MHGU-Effect-Timer.zip')

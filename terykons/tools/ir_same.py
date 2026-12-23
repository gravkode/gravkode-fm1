#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Kostiantyn Odynets
"""Retain IR for stack checks and inline helpers local to the DSP RAM kernels.

The device compiler can leave even trivial inline methods in flash. Walk only
direct calls from RAM code to inline helpers and the private registration
calculations. Cross-unit RAM calls and all other code keep their attributes.
The linker and ramcode.py still check the final disassembly.
"""
from pathlib import Path
import re
import sys

src, dst = map(Path, sys.argv[1:3])
ir = src.read_text()
if len(sys.argv) > 3 and (sys.argv[3].startswith(('vendor/plaits/', 'synth/')) or sys.argv[3] in ('dsp/grav_plaits.cpp', 'dsp/grav_engine.c', 'dsp/grav_fx.cpp')) and 'section ".app_ram"' in ir:
    bodies = {m[1]: m[0] for m in re.finditer(r'^define [^\n@]*@(\w+)\(.*?^}', ir, re.M | re.S)}
    todo = [name for name, fn in bodies.items() if 'section ".app_ram"' in fn]
    seen = set(todo)
    while todo:
        fn = bodies[todo.pop()]
        for name in re.findall(r'\bcall [^\n@]*@(\w+)\(', fn):
            if name in seen or name not in bodies:
                continue
            body = bodies[name]
            if not body.startswith('define linkonce_odr ') and 'ComputeRegistration' not in name and not name.startswith('fm_'):
                continue
            seen.add(name)
            todo.append(name)
            ir = ir.replace(body, re.sub(r' (#\d+)', r' alwaysinline \1', body, count=1))
dst.write_text(ir)

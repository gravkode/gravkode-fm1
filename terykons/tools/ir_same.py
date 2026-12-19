#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Kostiantyn Odynets
"""fm1.toml ir_pass: each unit's IR as it is. The build then makes every unit's code from its IR and keeps the
optimised IR beside it (build/*.opt.ll), which fm1.toml stack_check needs to follow the calls through pointers
(base/tools/stack_depth.py). The round trip makes the same code.

  ir_same.py IN.ll OUT.ll [UNIT]"""
import shutil
import sys

shutil.copyfile(sys.argv[1], sys.argv[2])

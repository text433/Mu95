#!/usr/bin/env python3
"""Put a new client build over an installed one: stage-build.py <build> <web-client>.

Same as the build half of Mu-Linux's stage-site.py, for when the game files stay.
"""
import hashlib
import os
import shutil
import sys

build, out = sys.argv[1:3]
digest = hashlib.sha1()
for name in ('main.js', 'main.wasm', 'main-asyncify.js', 'main-asyncify.wasm'):
    with open(os.path.join(build, name), 'rb') as f:
        digest.update(f.read())
    # In one step, so that nobody gets half a file.
    shutil.copyfile(os.path.join(build, name), os.path.join(out, name + '.new'))
    os.replace(os.path.join(out, name + '.new'), os.path.join(out, name))
with open(os.path.join(build, 'main.html'), encoding='utf-8') as f:
    page = f.read().replace('%MU_BUILD%', digest.hexdigest()[:12])
with open(os.path.join(out, 'main.html'), 'w', encoding='utf-8', newline='') as f:
    f.write(page)

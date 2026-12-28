#!/usr/bin/env python3
"""race.py FOLDER - times four everyday jobs on a copy of any folder. Run it on two computers with the same folder.
On a Mac it uses the programs Apple gives it, on Linux the pi-fast programs. Best of 4 runs, files already in memory.
Everything it makes goes into a new folder, which is deleted at the end."""
import os, subprocess, sys, tempfile, time
src = os.path.abspath(sys.argv[1]); mac = sys.platform == 'darwin'; w = tempfile.mkdtemp(prefix='race-', dir='.'); os.chdir(w)
subprocess.run(['cp', '-R', src, 'files'], check=True)
subprocess.run('find files -type f -print0 > names; xargs -0 cat < names > /dev/null', shell=True, check=True)
JOBS = [('checksums', '', '/sbin/sha256sum' if mac else 'khsum', 'xargs -0 {} < names > sums'),
        ('search', '', '/usr/bin/grep -rnIF uint32_t files' if mac else 'psearch uint32_t files', '{} > found'),
        ('zip', 'rm -f o.zip', '/usr/bin/zip -qr o.zip files' if mac else 'fz zip o.zip files', '{} > /dev/null'),
        ('unzip', 'rm -rf out', '/usr/bin/ditto -x -k o.zip out' if mac else 'fz unzip o.zip out', '{} > /dev/null')]
try:
    for name, before, program, line in JOBS:
        times = []
        for _ in range(4):
            if before: subprocess.run(before, shell=True)
            a = time.time(); subprocess.run(line.format(program), shell=True, env=dict(os.environ, LC_ALL='C')); times.append(time.time() - a)
        print(f'{name:10s} {min(times):6.2f} s   {program.split()[0]}')
    print('zip size', os.path.getsize('o.zip') // 10**6, 'MB')
finally:
    os.chdir('..'); subprocess.run(['rm', '-rf', w])

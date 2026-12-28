#!/usr/bin/env bash
# build.sh - checks the GNU bc 1.07.1 source here, adds the faster multiply and divide and builds ./bc here. Installs nothing.
# Needs: gcc make ed python3 wget
set -e; cd "$(dirname "$0")"; f=bc-1.07.1.tar.gz
[ -f $f ] || wget -q https://ftp.gnu.org/gnu/bc/$f
echo "62adfca89b0a1c0164c2cdca59ca210c1d44c3ffc46daf9931cf4942664cb02a  $f" | sha256sum -c -
rm -rf bc-1.07.1; tar xzf $f; cp fastnum.h bc-1.07.1/lib/; python3 patch.py bc-1.07.1/lib/number.c
cd bc-1.07.1; ./configure MAKEINFO=true CFLAGS="-O3 -std=gnu89 -march=native" >/dev/null 2>&1
{ make -C lib && make -C bc; } >make.log 2>&1 || { tail -n 5 make.log; exit 1; }
cp bc/bc ..; cd ..; echo 'built. Try:  time echo "scale=5000; 4*a(1)" | ./bc -l'

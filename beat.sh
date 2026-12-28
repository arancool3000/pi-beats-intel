#!/usr/bin/env bash
# beat.sh - measures this computer and says which Intel Core chips it beats in the same tests. Changes nothing, needs no admin rights.
# Tests that need a missing program are skipped:   sudo apt install sysbench bc cryptsetup-bin
set -u; export LC_ALL=C; won=0
say() { printf '\n\033[1m%s\033[0m\n' "$1"; }
# rate NAME MINE more|less  chip:score ...
rate() { local mine=$1 how=$2; shift 2; for x in "$@"; do local c=${x%%:*} v=${x##*:}
  if awk -v a="$mine" -v b="$v" -v h="$how" 'BEGIN{exit !(h=="more"?a>b:a<b)}'; then printf '  beats   %-10s %s\n' "$c" "$v"; won=$((won+1)); else printf '  loses to %-9s %s\n' "$c" "$v"; fi; done; }
echo "$(uname -m), $(nproc) cores, $(awk -F: '/model name|Model/{print $2; exit}' /proc/cpuinfo 2>/dev/null | sed 's/^ *//')"
if command -v sysbench >/dev/null; then
  s=$(sysbench cpu --cpu-max-prime=10000 --threads=1 --time=10 run | awk '/events per second/{print $4}'); say "Prime numbers, one core: $s events a second (Pi 500+: 2,661)"
  rate "$s" more i7-8665U:1645 i7-8565U:1554 i7-9850H:1529 i5-10310U:1467 i5-10400:1389 i7-9750H:1357 i5-9400H:1353 i7-6700:1313 i7-4790K:1292 i9-9900K:1270 i5-8350U:1231 i5-7300U:909
  s=$(sysbench cpu --cpu-max-prime=20000 --threads="$(nproc)" --time=10 run | awk '/events per second/{print $4}'); say "Bigger primes, every core: $s events a second (Pi 500+: 4,050)"
  rate "$s" more i5-10400F:4544 i5-9400F:3121 i7-8550U:3047 i5-5200U:983 i5-2410M:922
else echo "sysbench is missing, two tests skipped"; fi
if command -v openssl >/dev/null; then
  s=$(openssl speed -multi "$(nproc)" -seconds 3 -bytes 16384 -evp sha256 2>/dev/null | awk '/^sha256|^SHA256/{v=$NF} END{sub(/k$/,"",v); if(v>0) printf "%.0f",v/1000}'); [ -n "$s" ] && { say "SHA-256, every core: $s MB a second (Pi 500+: 5,943 in this quick test)"; rate "$s" more i9-9900K:3003; }
  s=$(openssl speed -seconds 3 -bytes 2097152 -evp sha1 2>/dev/null | awk '/^sha1|^SHA1/{v=$NF} END{sub(/k$/,"",v); if(v>0) printf "%.0f",v/1000}'); [ -n "$s" ] && { say "SHA-1, one core: $s MB a second (Pi 500+: 1,470 in this quick test)"; rate "$s" more i9-9900K:1167; }
else echo "openssl is missing, two tests skipped"; fi
if command -v bc >/dev/null; then
  a=$(date +%s.%N); echo 'scale=5000; 4*a(1)' | bc -l >/dev/null; s=$(awk -v a="$a" -v b="$(date +%s.%N)" 'BEGIN{printf "%.2f",b-a}'); say "5,000 digits of pi: $s seconds (Pi 500+: 15.97)"
  rate "$s" less i7-7700:13.80 i7-4770:14.98 i5-3570:17.17 i7-3770:17.87 i7-4600U:18.06 i7-3770K:18.75 i7-2600K:20.22 i5-3470:20.36 i7-980X:22.99 i7-2670QM:25.69 i7-960:25.83 i5-760:32.23 i5-540M:37.11
else echo "bc is missing, one test skipped"; fi
c=$(command -v cryptsetup || ls /sbin/cryptsetup /usr/sbin/cryptsetup 2>/dev/null | head -n1)
if [ -n "$c" ]; then s=$("$c" benchmark -h sha256 2>/dev/null | awk '/PBKDF2-sha256/{print $2; exit}'); [ -n "$s" ] && { say "Password hashing: $s tries a second (Pi 500+: 4,017,532)"; rate "$s" more i7-8665U:2092966; }; else echo "cryptsetup is missing, one test skipped"; fi
say "Wins: $won"

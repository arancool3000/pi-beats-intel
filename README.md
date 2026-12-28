# 🥧 A Raspberry Pi just beat a Core i9

**One Raspberry Pi 500+. No overclock. No graphics card. No help from another computer.**
**41 Intel Core chips beaten, each in at least one like-for-like test.**

### 👉 [See every match on the scoreboard](https://arancool3000.github.io/pi-beats-intel/)

| The whole chip, SHA-256 with OpenSSL 3.5 | MB a second |
|---|---|
| 🏆 **Raspberry Pi 500+**, 4 cores | **5,451** |
| Core i9-9900K, 8 cores, 8 threads | 3,003 |

🎬 **A 1080p Blender film, from the file to the video: 71 seconds**, with our own renderer for the Pi's graphics chip, [pifilm](https://github.com/arancool3000/pifilm). Blender on an M5 MacBook Air needs 77 seconds on its lowest settings and 506 as the film was made. The pictures are close, not the same.

**Everyday jobs, against a real MacBook Air M5** with the programs Apple gives it (11,237 files, 487 MB, the same on both, [script](tools/race)):

| Job | 🏆 Pi 500+ with pi-fast | M5 |
|---|---|---|
| Search inside every file | **0.06 s** | 0.67 s |
| Unzip | **0.46 s** | 1.92 s |
| Zip | **2.75 s** | 7.19 s |
| Checksum every file | **0.19 s** | 0.37 s |

Our programs use all four cores and Apple's use one, so better programs win here, not the chip.

And it does not stop there:

- 🥇 **Finding primes, one core: 2,661 to the i9-9900K's 1,270** \*
- ⚡ **2.3 to 2.5 times the i9's work for each watt** in Geekbench 6 and 7-Zip, whole Pi against bare i9 chip
- 🧠 **[A rewritten `bc`](faster-bc)** does 5,000 digits of pi in 0.17 s. The i9 needs 11.74 s with the ordinary one, and an M5 MacBook Air 0.67 s with the one Apple gives it. (With ours the M5 needs 0.05 s: the program wins, not the chip)
- 🧩 **[Our own hashing](tools/hashrace)** on every core: SHA-256 at 9,916 MB a second to the i9's 3,003, SHA-1 at 7,921 to 6,746
- 🔥 **All four Pi cores beat all six cores of an i5-9400F**: 4,050 to 3,121
- 🎬 **4K film: 148 frames a second**, against 94 for an i7-4790 on the same file
- 🔐 **Password hashing: 1.9 times an i7-8665U**
- 🧮 **5,000 digits of pi in 15.97 s with the ordinary `bc`**, ahead of an i7-3770K, i7-2600K and i7-980X
- 📁 **Checking files with SHA-256: 2.4 times an i7-4770**, core against core

\* That i9 was measured at its 3.6 GHz base speed. At its full 5 GHz it would reach about 1,760 by our sum. The Pi still wins.

## Get the fast programs

One line, on any 64-bit Linux on a Raspberry Pi:

```sh
curl -fsSL https://arancool3000.github.io/pi-beats-intel/install.sh | sh
```

No `curl`? Use `wget -qO-` in place of `curl -fsSL`. No admin rights, no overclock, no system files. You get `fastbc`, `fz` (zips with every core), `psearch` (finds a word in all files) and, on a Pi 5, 500 or 500+, `khsum` (SHA-256 with every core). Tested on Ubuntu, Debian, Alpine, Fedora and openSUSE, all on a Pi 500+. It makes these jobs faster, not the whole computer. Remove it with the same line ending in `| sh -s -- --remove`.

## Don't believe it? Run it

```sh
sudo apt install sysbench bc cryptsetup-bin
git clone https://github.com/arancool3000/pi-beats-intel && cd pi-beats-intel
./beat.sh
```

It measures *your* computer and tells you which of these chips it beats. It changes nothing.

## The honest bit

The Pi is **not** a faster computer than an i9: in Geekbench 6 on all cores that i9 scores about four times as much, 8,045 to 1,979. These are single jobs that suit it: its cores are quick at dividing, and it has hardware for hashing and H.265 video that older Intel chips lack.

It loses clearly at everyday speed (Geekbench 6: about 900 / 2,100 for a Pi 5), at graphics (glmark2 1,589 against 6,124 for sixth-generation Core graphics), at web pages and at compiling. Intel chips from about 2020 on divide and hash much faster, and a 12th-generation i7 wins the first test with about 3,900.

The Intel numbers were published by other people on their own machines. Every one is linked under "Table and sources" on the [scoreboard](https://arancool3000.github.io/pi-beats-intel/), with the differences that matter. Found a mistake, or a chip we should fight next? Open an issue.

The film test uses our open driver for the Pi 5's video chip: [pi5-hevc-vaapi](https://github.com/arancool3000/pi5-hevc-vaapi).

Measured in December 2026 on a Raspberry Pi 500+ (16 GB, 2.4 GHz), Ubuntu 26.04, no monitor connected. Made with the help of Claude (Anthropic). MIT licence, except `faster-bc`, which is GPL like `bc` itself. Not connected with Raspberry Pi Ltd or Intel.

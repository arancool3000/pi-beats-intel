# bc, about 19 times faster

GNU `bc` 1.07.1 works on one decimal digit at a time. This change packs nine digits together for multiplying and dividing long numbers. Every digit of every answer stays the same.

| 5,000 digits of pi, `echo "scale=5000; 4*a(1)" \| bc -l` | Seconds |
|---|---|
| Raspberry Pi 500+, this version | **0.85** |
| Core i9-9900K, ordinary `bc` ([published](http://tuxshell.blogspot.com/2009/08/bc-as-cpu-benchmark.html)) | 11.74 |
| Raspberry Pi 500+, ordinary `bc` | 15.98 |

This is a win for better software, not for the chip: an i9 running this version would speed up too, and would very likely be ahead again.

```sh
./build.sh                          # downloads bc from gnu.org, checks it, builds ./bc here
python3 check.py ./bc /usr/bin/bc 1 45   # compares random sums with your own bc for 45 seconds
```

Checked with about 1.27 million random and awkward sums against Ubuntu's `bc` 1.07.1: no differences. 227,000 of those ran with GCC's address and undefined-behaviour checks on: no errors.

GPL version 3 or later, like `bc` itself (see COPYING). The rest of this repository is MIT.

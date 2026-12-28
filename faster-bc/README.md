# bc, about 95 times faster

GNU `bc` 1.07.1 works on one decimal digit at a time. This change packs nine digits together for multiplying and dividing long numbers, multiplies four pairs at a time on 64-bit ARM, adds eight digits at a time, skips the zeros at the front and does not work out digits that `bc` throws away. Every digit of every answer stays the same.

| 5,000 digits of pi, `echo "scale=5000; 4*a(1)" \| bc -l` | Seconds |
|---|---|
| MacBook Air M5, this version | 0.05 |
| **Raspberry Pi 500+, this version** | **0.17** |
| MacBook Air M5, the `bc` 7.0.3 that Apple gives it | 0.67 |
| MacBook Air M5, ordinary GNU `bc` | 6.02 |
| Core i9-9900K, ordinary `bc` ([published](http://tuxshell.blogspot.com/2009/08/bc-as-cpu-benchmark.html)) | 11.74 |
| Raspberry Pi 500+, ordinary `bc` | 15.98 |

This is a win for better software, not for the chip: give the M5 the same program and it is ahead again. An i9 very likely would be too.

```sh
./build.sh                          # uses the bc source here, builds ./bc
python3 check.py ./bc /usr/bin/bc 1 45   # compares random sums with your own bc for 45 seconds
```

Checked against Ubuntu's `bc` 1.07.1 with about 1.05 million random and awkward sums: no differences. 194,000 of them ran with GCC's address and undefined-behaviour checks on: no errors.

GPL version 3 or later, like `bc` itself (see COPYING). The rest of this repository is MIT.

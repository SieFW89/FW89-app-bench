# 7cmBench for FW89

Open `bench.pkg89` in Files and install **7cmBench**. The slider phone, ruler,
pixel font and score bars use the MIT-licensed 7cmOS artwork and drawing code
from `native/bench` at revision `673780f`. The 132×176 layout redraws fine
labels at native resolution.

| Screen | Controls |
| --- | --- |
| Home | Start or centre runs all four CPU tests. # recalls the last complete result. |
| Running | Back or centre cancels. Switching apps interrupts the run. |
| Result | Centre opens Tests. Retry starts again. Back returns home. |
| Tests | Up and Down scroll through raw rates, individual scores and chip information. Back returns to the result. |

The home screen shows the best overall score. Completed runs replace
`/data/fw89var/apps/bench.results` with the latest rates and best score.
Older FW89 1.0 saves initialize both from the last CPU run. Incomplete runs
preserve the previous save. **Not saved** indicates a storage error.

## Measurement

This is a single-core port of the MIT-licensed CPU kernels in `7cmOS/native/bench/cpu.c`.
The work buffer is always 240×320 RGB565. The preview scales to the panel.

| Test | Work per second | Nokia 2780 Flip |
| --- | --- | ---: |
| Life | Generations | 496.106 |
| Julia | Millions of iteration checks | 217.612 |
| Ruler | Millions of samples from a 2 MiB texture | 32.1344 |
| Rays | Frames at four rays per pixel | 15.4256 |

Each test gets at least 700 ms of warmup and 5 s of timed work. Foreground timer
callbacks run short batches. Timing excludes setup, screen updates and waits between
callbacks, so a full run can take longer than 23 seconds. Julia and Rays interleave
scanlines and count the actual work done even when a frame is unfinished.

Each score is 7 cm times the measured rate divided by the matching Nokia median from
`7cmOS/native/bench/reference.h`. The CPU score is their geometric mean. The large number
and ruler show the 7cmOS overall score, the average of CPU and GPU. FW89 lacks
the Android OpenGL ES engine, so the GPU row reads **No answer** and contributes
zero. A CPU score of 7.00 cm therefore gives 3.50 cm overall. The CPU row
shows the full CPU score. Displayed lengths are rounded to two decimals after
calculation. Emulator results measure the emulated environment.

## Build and test

From this directory with a prepared FW89 checkout and ARM GNU tools on PATH, run

```sh
FW89=../../FW89
python3 "$FW89/tools/sdk/fw89pkg.py" build --sdk "$FW89/build/sgold2-240x320/sdk" .
python3 "$FW89/tools/sdk/fw89pkg.py" check bench.pkg89
mkdir -p build
cc -std=c17 -O2 -ffp-contract=off -Wall -Wextra -Werror -Isrc src/cpu.c tests/cpu.c -lm -o build/check
build/check
cc -std=c17 -O2 -Wall -Wextra -Werror -Isrc -I"$FW89/sdk/include" -DFW89_APP_NAME='"bench"' \
  src/cpu.c src/results.c tests/results.c -lm -o build/results
build/results
cc -std=c17 -O2 -Wall -Wextra -Werror -Isrc src/cpu.c src/draw.c src/view.c tests/view.c -lm -o build/view
build/view
```

The host test compares fixed-time frame checksums and work counts to the original Linux
host kernels, repeats the run, and checks reference scaling and invalid rates. Different
math libraries can change floating-point frame checksums.

The storage test uses an in-memory file to check round trips, replacement failures, incomplete runs and damaged or truncated files.


The display test checks the 240×320 result and three scroll positions against
the original English and Russian pixel checksums. For a direct comparison
against the 7cmOS kernels, run `tests/compare.sh` on Linux with a local checkout
at `../../7cmOS/native/bench` or set `BENCH_SOURCE` to that directory. It checks
every pixel and work count at five times per workload and compares overall scores.

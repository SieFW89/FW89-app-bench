# 7cmBench for FW89

Install `bench.pkg89` from Files and open **7cmBench** in Apps. Press Run or the centre key
to start. Cancel or centre interrupts a run. Leaving the app also cancels a run. Use Left and
Right after completion to cycle through the CPU score and the four individual scores.

After all four tests succeed, FW89 replaces `/data/fw89var/apps/bench.results` with
the latest four rates. Reopening the app or cancelling a rerun restores **Last CPU score**.
Press Again or centre to rerun. Incomplete runs leave the saved result intact. **Not saved**
means the current score is available only on screen. The app checks file size, format version,
checksum and score ranges before displaying saved results.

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
`7cmOS/native/bench/reference.h`. The CPU score is their geometric mean. If an allocation
fails, that test displays **No memory** and the CPU score shows **Incomplete**.
FW89 lacks the Android OpenGL ES engine used by 7cmOS, so there is no GPU or combined
score. Different compiler, scheduling and core counts limit comparisons. Emulator
results measure the emulated environment.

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
```

The host test compares fixed-time frame checksums and work counts to the original Linux
host kernels, repeats the run, and checks reference scaling and invalid rates. Different
math libraries can change floating-point frame checksums.

The storage test uses an in-memory file to check round trips, replacement failures, incomplete runs and damaged or truncated files.

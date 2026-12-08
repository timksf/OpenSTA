# libfst

FST (Fast Signal Trace) waveform reader used by `read_fst`
(`power/FstParse.cc`). FST files are written by Verilator, Icarus
Verilog, GHDL and GTKWave's vcd2fst.

These files are unmodified copies of libfst from GTKWave by Tony Bybell
(2023), with its bundled compressors:

| File | Origin | License |
| --- | --- | --- |
| `fstapi.c`, `fstapi.h`, `fst_win_unistd.h` | GTKWave libfst | MIT |
| `lz4.c`, `lz4.h` | LZ4 1.9.5 by Yann Collet | BSD 2-Clause |
| `fastlz.c`, `fastlz.h` | FastLZ by Ariya Hidayat | MIT |

The license text is at the top of each file. Only the reader is used.
`FST_CONFIG_INCLUDE=<fstapi.h>` is defined in the build so no autoconf
`config.h` is needed.

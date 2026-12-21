# SHANTI 0.8.0-beta2

Original OP-1, Hundekraft 3.3.2 SDK. Beta build derived from nicolasfpauly/tanpura-shanti, native-shanti-rc4 (old directory). Keep your previous shanti.knl for rollback. Transfer build/shanti.knl using the Workshop plugin transfer. Same engine name and preset words. Existing presets will sound different.

Blue colours the string. Green adds slow movement to the upper partials and shadow voice alongside its original body control. White moves through A, AU and M. Red blends the vocal. At 95% the counterclockwise afterimage begins. At 100% tilt the instrument to steer the trails. The native drawing stays at full resolution. Feedback runs on a half-resolution grid at up to 12.5 Hz. Test with the synth screen open.

Six independent voices. Three moving modes and three formants replace twelve modes and four formants. Pitch and filter caching, shorter delay history, lazy initialisation, cached Om and a bounded RGB565 feedback buffer reduce work. Hardware timing, 3.4 beta compatibility and dropouts remain unverified.

## Rebuild and validate

Use Python 3 and the unmodified Hundekraft 3.3.2 source. Put bfin-elf-gcc and bfin-elf-ld on PATH (here GCC 7.3.0 nolibc bfin-uclinux tools under those names).

    python3 tools/build.py --sdk "$SDK"
    K="$SDK/ext/kennel/synth_sdk/kennel"
    gcc -O2 -I"$K" tests/loader.c "$K/kn_load.c" -o loader
    ./loader build/shanti.knl 0x01000000 new.bin
    gcc -O2 -fsanitize=undefined -Itests/include tests/shanti_audio.c -lm -o audio
    ./audio --test
    ./audio --render patch demo.wav
    gcc -O1 -fsanitize=address,undefined -Itests/include tests/orbit.c -o display
    ./display
    bash bench.sh

See orbit.log for simulated screen checks. See log for host audio tests. timings.txt lists voice count, case, old and new microseconds per 64-sample block and percentage saving. Median of five GCC -O3 host runs over 25,000 sustained blocks. Excludes UI, firmware, note-on callback and effects. The C loader checks CRC and relocation without executing Blackfin code. The patch file provides a six-note example for the host renderer.

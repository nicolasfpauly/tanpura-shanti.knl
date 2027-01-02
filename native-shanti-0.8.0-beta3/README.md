# Shanti 0.8.0-beta3 · HK 3.4 beta 35

Local candidate for the original OP-1. Based on native-shanti-0.8.0-beta2.
Build with the official beta 35 SDK and Blackfin tools on PATH.

    python3 tools/build.py --sdk "$SDK"
    K="$SDK/ext/kennel/synth_sdk/kennel"
    clang -O2 -I"$K" tests/loader.c "$K/kn_load.c" -o loader
    ./loader build/shanti.knl 0x01000000 image.bin
    clang -O2 -Itests/include tests/shanti_audio.c -o audio
    ./audio --test
    clang -O2 -Itests/include tests/orbit.c -o orbit
    ./orbit
    clang -O1 -fsanitize=address,undefined -Itests/include tests/compare.c -o compare
    ./compare > frames.txt
    shasum -a 256 frames.txt

The coverage mask becomes a column-indexed cache after painting. Shape generation
uses the inactive orbit slot. The next orbit tick overwrites it before swapping.
The Om mask stores alpha directly. No additional heap allocation.

Workshop accounting, both builds on the same SDK: 586810 to 302702 bytes.
SDK relocation uses 302672 bytes at 0x01000000.
Run the same compare.c in the beta2 tests directory to compare frame hashes.
The host harness stubs native SVG and text. Check those layers and frame timing
on hardware before publishing. Six-voice render and sweep matched beta2 exactly.
f4edc35220ccc1fab23579d0e6f34c99eb4b721b9c8704cbe477be1e9b1862c4  frames.txt

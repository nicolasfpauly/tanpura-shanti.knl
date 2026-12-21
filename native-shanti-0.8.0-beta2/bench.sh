for v in old shanti; do gcc -O3 -Itests/include -DSHANTI_DSP="\"../$v/tanpura.c\"" tests/bench.c -lm -o bench-$v; done
for i in 1 2 3 4 5;do ./bench-old > old$i; ./bench-shanti > new$i;done

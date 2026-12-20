#!/bin/bash
# Runs the real pattern editor and sequencer code on a PC (x86-64 Linux, g++), with a fake screen,
# pads and instruments. Checks the Matrix and the melodic modes. Usage: util/padmodes-sim/run.sh
HERE=$(cd "$(dirname "$0")" && pwd); OUT=$(mktemp -d); cd "$HERE/../../core" || exit 1
INC='-I./include -I./config -I./source -I./synth -I./libs -I./libs/Audio -I./libs/ElapsedMillis -I./libs/SerialFlash -I./libs/SPI -I./libs/Audio/utility -I./libs/FT812 -I./libs/fonts -I./libs/NewDisplay -I./interface -I./effector -I./FileManager -I./Exporter -I./AudioEngine -I./libs/Audio/Polyverb -I./AudioEngine/ConstantValues -I./AudioEngine/MasterEnhancer -I../util/include -I../util/3rdparty -I../synth/include'
DEF='-DPLATFORM_IMX -DFEATURE_SYNTH -D__NEWLIB__ -DKINETISK -D__MK66FX1M0__ -DF_CPU=180000000 -DUSB_MIDI -DTEENSYDUINO=142 -DARDUINO=10805 -DAUDIO_PERFORMANCE_INFO_ENABLED -DMEMORY_USAGE_INFO_ENABLED -DNDEBUG'
FL='-std=gnu++20 -g -O0 -w -fpermissive -includecstdint -fno-exceptions -fno-pie -fno-access-control -Dstatic_assert(...)= '
for f in interface/patternEditor/fPatternEdit interface/patternEditor/gPatternEdit source/mtSequencer source/mtSequencer_patternEdit interface/core/modulesBase source/mtPadsBacklight FileManager/fileManagerUndo interface/core/interfaceConstData; do
  g++ $FL $DEF $INC -S $f.cpp -o "$OUT/x.s" && sed -i 's/^\s*cpsi[de] i.*$/\tnop/I' "$OUT/x.s" && as "$OUT/x.s" -o "$OUT/$(basename $f).o" || exit 1
done
R=0
for t in base usage kit; do
  cp "$HERE/tests_$t.inc" "$OUT/tests.inc"; rm -f "$OUT/sim.o" "$OUT/stub.o"
  g++ $FL $DEF $INC -I"$OUT" -iquote "$OUT" -c "$HERE/sim.cpp" -o "$OUT/sim.o" || exit 1
  (cd "$OUT" && python3 "$HERE/mkstub.py" && as stub.s -o stub.o && g++ -no-pie -Wl,--allow-multiple-definition sim.o $(ls *.o | grep -v ^sim.o) -o sim && ./sim) || R=1
done
exit $R

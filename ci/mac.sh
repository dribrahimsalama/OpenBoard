#!/bin/bash
set -euo pipefail
# Run on a clean arm64 runner with the Teacher checkout in ./src.
test "$(uname -m)" = arm64
fetch() {
  curl -fsSL --retry 4 "$1" -o "$2"
  echo "$3  $2" | shasum -a 256 -c -
}
fetch https://github.com/OpenBoard-org/OpenBoard/releases/download/v1.7.7/OpenBoard-1.7.7.dmg base.dmg 23a0c2eb78a21f7edf36649c6cd99890a819a757d4f5f8b0498e13dac0353a88
test ! -e /Applications/OpenBoard.app
hdiutil attach base.dmg -readonly -nobrowse -mountpoint "$PWD/base"
ditto base/OpenBoard.app /Applications/OpenBoard.app
hdiutil detach "$PWD/base"
fetch https://poppler.freedesktop.org/poppler-23.06.0.tar.xz poppler.tar.xz d38c6b2f31c8f6f3727fb60a011a0e6c567ebf56ef1ccad36263ca9ed6448a65
fetch https://github.com/stachenov/quazip/archive/refs/tags/v1.4.tar.gz quazip.tar.gz 79633fd3a18e2d11a7d5c40c4c79c1786ba0c74b59ad752e8429746fe1781dd6
fetch https://ffmpeg.org/releases/ffmpeg-4.4.5.tar.xz ffmpeg.tar.xz f9514e0d3515aee5a271283df71636e1d1ff7274b15853bcd84e144be416ab07
for f in poppler.tar.xz quazip.tar.gz ffmpeg.tar.xz; do tar xf "$f"; done
cp -R src/teacher-mac/generated/poppler-23.06.0/poppler/. poppler-23.06.0/poppler/
(cd ffmpeg-4.4.5 && ./configure --disable-everything --disable-asm --disable-autodetect --disable-programs --disable-doc)
mkdir ffinclude build chem
for d in libavcodec libavformat libavutil libswresample libswscale; do ln -s "../ffmpeg-4.4.5/$d" ffinclude/; done
cp src/teacher-mac/teacherpch.h .
cp src/OpenBoard.pro open.pro
python3 src/teacher-mac/config.py
echo 'QT += webenginewidgets webchannel positioning' >> src/Teacher.pro
(cd build && qmake ../src/Teacher.pro && make -s -j3)
sh src/teacher-mac/package.sh
bash src/ci/dmg.sh
# Check the packaged app after copying it from the read-only installer.
mkdir installed
hdiutil attach dist/OpenBoard-Teacher-arm64.dmg -nobrowse -readonly -mountpoint "$PWD/teacher-volume"
test -L teacher-volume/Applications
ditto "teacher-volume/OpenBoard Teacher.app" "installed/OpenBoard Teacher.app"
hdiutil detach "$PWD/teacher-volume"
codesign --verify --strict "installed/OpenBoard Teacher.app"
python3 src/ci/smoke.py "installed/OpenBoard Teacher.app/Contents/MacOS/OpenBoardTeacher"

set -e
cd "$(dirname "$0")"
python3 config.py
mkdir -p build
cd build
../bin/qmake ../src/Teacher.pro >config.log 2>&1
make -k -j5 >build.log 2>&1

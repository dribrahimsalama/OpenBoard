#!/bin/bash
set -euo pipefail
app="OpenBoard Teacher.app"
exe="$app/Contents/MacOS/OpenBoardTeacher"
test -x "$exe"
mkdir -p dist "$app/Contents/Resources/Chemistry"
cp src/ci/chemistry.json "$app/Contents/Resources/Chemistry/index.json"
cp src/LICENSE "$app/Contents/Resources/Teacher-LICENSE.txt"
while read -r path; do
  if [[ "$path" = /* && "$path" != /System/* && "$path" != /usr/lib/* ]]; then
    install_name_tool -delete_rpath "$path" "$exe"
  fi
done < <(otool -l "$exe" | awk '/cmd LC_RPATH/{getline;getline;print $2}')
codesign --force --sign - "$app"
codesign --verify --strict "$app"
stage=$(mktemp -d "$PWD/dmg.XXXXXX")
cp -cR "$app" "$stage/"
ln -s /Applications "$stage/Applications"
dmg=dist/OpenBoard-Teacher-arm64.dmg
hdiutil create -volname 'OpenBoard Teacher' -srcfolder "$stage" -format UDZO -ov "$dmg"
hdiutil verify "$dmg"
(cd dist && shasum -a 256 *.dmg > SHA256SUMS.txt)

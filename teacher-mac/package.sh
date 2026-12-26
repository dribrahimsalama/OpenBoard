set -e
app="OpenBoard Teacher.app"
base=/Applications/OpenBoard.app
if [ ! -d "$app" ];then
 cp -cR "$base" "$app"
fi
contents="$app/Contents"
p="$contents/Info.plist"
/usr/libexec/PlistBuddy -c 'Set :CFBundleIdentifier local.openboard.teacher' "$p"
plutil -replace CFBundleName -string "OpenBoard Teacher" "$p"
plutil -replace CFBundleDisplayName -string "OpenBoard Teacher" "$p"
plutil -replace CFBundleExecutable -string "OpenBoardTeacher" "$p"
plutil -replace CFBundleDocumentTypes.0.LSHandlerRank -string None "$p"
if test -f "$contents/MacOS/OpenBoard";then mv "$contents/MacOS/OpenBoard" stock-backup;fi
etc="$contents/Resources/etc"
cp "$etc/OpenBoard.css" "$etc/OpenBoard Teacher.css"
sed -e 's/^EnableAutomaticSoftwareUpdates=.*/EnableAutomaticSoftwareUpdates=false/' -e 's/^EnableSoftwareUpdates=.*/EnableSoftwareUpdates=false/' -e 's/^EnableStartupHints=.*/EnableStartupHints=false/' -e 's/^UseMultiscreenMode=.*/UseMultiscreenMode=false/' -e 's/^RunInWindow=.*/RunInWindow=true/' -e 's/^PreferredLanguage=.*/PreferredLanguage=en/' -e 's/^PenLineWidthIndex=.*/PenLineWidthIndex=1/' "$etc/OpenBoard.config" > "$etc/OpenBoard Teacher.config"
if [ -f chem/Sheets/index.json ]; then
 mkdir -p "$contents/Resources/Chemistry"
 cp chem/Sheets/*.pdf chem/Sheets/index.json "$contents/Resources/Chemistry/"
fi
if [ -f build/Teacher ];then
 cp build/Teacher "$contents/MacOS/OpenBoardTeacher"
 exe="$contents/MacOS/OpenBoardTeacher"
 if otool -l "$exe" |grep -Fq "$PWD/lib";then install_name_tool -delete_rpath "$PWD/lib" "$exe";fi
 codesign --force --sign - "$app"
 codesign --verify --strict "$app"
fi

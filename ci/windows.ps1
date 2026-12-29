# Use a fresh workspace containing src and OpenBoard-ThirdParty, with MSVC and Qt on PATH.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = $PWD.Path
$third = "$root/OpenBoard-ThirdParty"
$product = "$root/product"
New-Item -ItemType Directory -Path $product,"$product/Chemistry","$root/dist" | Out-Null
Push-Location src
# Upstream's .pri lists QuaZip headers but expects a separate import library.
# Build its pinned sources directly against the runner's Qt instead.
$project = (Get-Content OpenBoard.pro -Raw).Split('BUILD_DIR = build',[StringSplitOptions]::None)[0]
$project = $project.Replace('debug_and_release','release')
# VERSIONINFO allows four 16-bit fields. The fifth field is a six-digit build date.
$project = $project.Replace(',$$VERSION_BUILD','').Replace('$${VERSION}.$${SVN_VERSION}', '$${VERSION}')
$project += @'

TARGET = OpenBoardTeacher
CONFIG -= debug debug_and_release
CONFIG += release
QT += axcontainer
RC_FILE = resources/win/OpenBoard.rc
RESOURCES += resources/OpenBoard.qrc
DEFINES += NOMINMAX _CRT_SECURE_NO_WARNINGS
QMAKE_CXXFLAGS += /MP3 /utf-8 /bigobj
THIRD = $$PWD/../OpenBoard-ThirdParty
include($$THIRD/libs.pri)
LIBS -= -lquazip
include($$THIRD/quazip/quazip.pri)
# The vendor .pri omits these QObject headers. qmake must run moc on both.
HEADERS += $$THIRD/quazip/quazip/quagzipfile.h $$THIRD/quazip/quazip/quaziodevice.h
SOURCES += $$files($$THIRD/quazip/quazip/*.cpp) $$files($$THIRD/quazip/quazip/*.c)
LIBS += -lUser32 -lGdi32 -lAdvApi32 -lOle32
DESTDIR = ../product
OBJECTS_DIR = build/obj
RCC_DIR = build/rcc
UI_DIR = build/ui
MOC_DIR = build/moc
'@
Set-Content -Path Teacher.pro -Value $project -Encoding utf8NoBOM
qmake Teacher.pro
nmake /NOLOGO /S
Pop-Location
$exe = "$product/OpenBoardTeacher.exe"
windeployqt --release --no-compiler-runtime $exe
Copy-Item "$third/poppler/bin/*.dll","$third/openssl/openssl-3.0.15-win64/bin/*.dll","$third/zlib/1.2.11/bin/zlib.dll" $product -Force
Copy-Item src/resources/etc,src/resources/library,src/resources/fonts,src/resources/startupHints $product -Recurse
Copy-Item src/LICENSE "$product/Teacher-LICENSE.txt"
Copy-Item src/ci/chemistry.json "$product/Chemistry/index.json"
Copy-Item "$product/etc/OpenBoard.css" "$product/etc/OpenBoard Teacher.css"
(Get-Content "$product/etc/OpenBoard.config") -replace '^(EnableAutomaticSoftwareUpdates|EnableSoftwareUpdates|EnableStartupHints|UseMultiscreenMode)=.*','$1=false' -replace '^RunInWindow=.*','RunInWindow=true' |
  Set-Content "$product/etc/OpenBoard Teacher.config" -Encoding utf8NoBOM
# App-local runtime for a non-admin install.
Copy-Item "$env:VCToolsRedistDir/x64/Microsoft.VC*.CRT/*.dll" $product -Force
foreach ($item in 'OpenBoardTeacher.exe','Qt6WebEngineCore.dll','QtWebEngineProcess.exe','platforms/qwindows.dll','poppler.dll','zlib.dll','etc/OpenBoard Teacher.config') {
  if (!(Test-Path "$product/$item")) { throw "Missing $item" }
}
$compiler = "${env:ProgramFiles(x86)}/Inno Setup 6/ISCC.exe"
if (!(Test-Path $compiler)) { choco install innosetup --yes --no-progress }
& $compiler /Qp "/DBuildNumber=$env:GITHUB_RUN_NUMBER" src/ci/teacher.iss
$file = Get-Item dist/OpenBoard-Teacher-x64-Setup.exe
$test = "$env:RUNNER_TEMP/TeacherTest"
$install = Start-Process $file.FullName -ArgumentList '/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',("/DIR=`"$test`"") -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "Installation failed: $($install.ExitCode)" }
python src/ci/smoke.py "$test/OpenBoardTeacher.exe"
"$((Get-FileHash $file.FullName).Hash)  $($file.Name)" | Set-Content dist/SHA256SUMS.txt

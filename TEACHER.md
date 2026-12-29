# OpenBoard Teacher

Download the latest [Mac and Windows installers](https://github.com/dribrahimsalama/OpenBoard/releases/latest). See [installer builds](ci/README.md) for macOS and Windows targets. The local development notes below describe the original Mac build.

This community build starts from OpenBoard v1.7.7. It uses a separate document library under Application Support and leaves the original Mac PDF workflow alone. It is an experimental local build for Apple Silicon. Automatic updates are disabled. See LICENSE for the upstream license.

## Save and return

**Save** or Command S writes the current lesson in the Teacher Documents library. Snap to Grid uses Command Option G. When quitting, choose **Save & Quit**, **Discard Changes** or **Cancel**. Discard restores all pages of the current lesson to your last manual save since opening it, or to the version you opened. It removes a new unsaved startup board. Switching lessons starts a new restore point. Teacher keeps a temporary copy of the active lesson for Discard and clears it on normal exit. Launch Teacher without opening a file to choose Reopen or Start blank. The recovery prompt uses the last recorded document and page in the library. Opening a document explicitly takes priority. Start blank leaves saved lessons in Documents.

While in board mode, Teacher checks every 20 seconds for changes when no mouse button is down and no modal dialog is open. This is a best-effort checkpoint. A crash can lose work since the last successful save. Save manually before shutting down. Export a separate copy for long-term backup.

**Colours** replaces the five toolbar swatches and opens 70 swatches plus a custom picker. Choose the pen or highlighter first. The two tools remember independent colours. Reopen Colours and click Favourite to keep the current ink in the top row. Up to ten favourite and ten recent colours are stored locally.

## Chemistry reference

Choose the flask **Chemistry** or press Command Shift D. Select UK A level or GCSE and the exam board, then choose the topic. Every specification starts with its periodic table. Use + and − to zoom, drag to pan and Fit to reset. Close or Escape returns to your lesson. Open on board imports that sheet as a separate document for handwriting. Original PDF opens the publisher's website and needs internet access.

These are teaching references from specific editions. Check the publisher's current instructions for the examination series. International GCSE and International A Level use separate specifications.

## Teaching

Choose **Open File** on the board toolbar. Select a PDF, a Word document (.doc or .docx), a PowerPoint presentation (.ppt or .pptx), or an Excel workbook (.xls or .xlsx). The first page opens at **Fit Width**. In **Fit Width**, scroll through one continuous column with the wheel, trackpad, or Hand tool. Up and Down move a short distance. Page Up and Page Down move most of a screen. Space advances. The active page follows the middle of the window. Click a different visible page to work on it or click a preview on the left to jump to a page. Drag the edge of the sidebar to resize it or click its tab to hide or show it.

**Extend** adds half the original page height below the active page. Click it again for more space. The added area and your ink are saved in the Teacher library. Turn Fit Width off for standard single-page navigation or manual zoom. A stroke belongs to the page where it starts. Lift the pen before writing on a different page. OpenBoard clears the current undo history when the active page changes.

PDFs go directly into the OpenBoard library. Office import requires LibreOffice in /Applications. For each import the app creates a temporary directory containing a working copy, a fresh LibreOffice profile and a converted PDF. It runs LibreOffice locally without a window. The temporary directory is removed on normal completion, cancellation and handled errors. A forced quit or power failure may leave a temporary directory. The lesson retains its own PDF so annotations and pages work without the original file.

Pages are static printouts. Presentations lose animations, video and interactive features. Spreadsheet pages follow the workbook's print settings. Set print areas and scaling in Excel if a sheet spans many pages. Fonts and spacing can differ from Microsoft Office. For exact appearance, export to PDF from the source application. Password-protected files require an unlocked copy.

**Pens** offers Standard, Smooth, Calligraphic, Brush, Highlighter and Magic (Command Option 1 through 6), plus line and pointer. Magic ink expires roughly four seconds after release. Command Shift W toggles Fit Width.

## Build

For the custom package, clone this branch into an empty build directory as the subdirectory `src`. Copy the contents of `src/teacher-mac/` into the build directory. Download the Updates.xml file mentioned below as qt.xml. Run the steps from the build directory. Use a separate, unique bundle identifier if distributing a derivative.



Use a fresh directory on macOS with Xcode command-line tools, Python 3, Homebrew OpenSSL headers and the original arm64 OpenBoard 1.7.7 in /Applications. The project links its packaged runtime libraries. These external SDKs and binaries are excluded.

* Extract Qt 6.9.3 macOS clang_64 into this directory with bin/qmake here. get.py uses qt.xml from https://download.qt.io/online/qtsdkrepository/mac_x64/desktop/qt6_693/qt6_693/Updates.xml to fetch the selected modules.
* Extract Debian Qt 6.8.2 qt6-webengine-dev and qt6-declarative-dev amd64 headers under usr/include/x86_64-linux-gnu/qt6. Only headers are used. The runtime uses the existing Mac frameworks. Check ABI compatibility before changing dependencies.
* Extract QuaZip 1.4 into quazip-1.4 and Poppler 23.06.0 into poppler-23.06.0. Overlay the headers from generated/ on the corresponding paths, including CMS support.
* Extract FFmpeg 4.4.5 into ffmpeg-4.4.5 and run ./configure --disable-everything --disable-asm --disable-autodetect --disable-programs --disable-doc there. Create ffinclude and link libavcodec, libavformat, libavutil, libswresample and libswscale inside it to the respective FFmpeg directories.
* For the offline chemistry viewer, use the source URLs listed in `src/teacher-mac/chem/urls` to obtain the PDFs for local use. Save as CODE.pdf in a fresh input directory, for example 7405.pdf. Install PyMuPDF and run `python3 src/teacher-mac/chem/prepare.py INPUT chem/Sheets`. Check the extracted pages against the current editions. The source archive excludes the board PDFs.
* Run sh make.sh then sh package.sh from here on APFS. This builds the local ad hoc signed OpenBoard Teacher.app alongside src. The bundle is not notarized. Check codesign --verify --strict before use.

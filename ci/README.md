# OpenBoard Teacher installers

The Teacher source lives on the **teacher** branch. The workflow builds the checked-out revision on fresh Apple Silicon and Windows x64 runners. Each push to teacher, main or master containing the workflow, and each teacher-* tag, starts both jobs. Manual dispatch requires the workflow to be on the default branch. No release is published.

Look in **Actions → Teacher installers → run → Artifacts**. Download and extract the archive for your system. It contains an installer and SHA256SUMS.txt. Builds expire after 14 days. These are development builds. The DMG is ad-hoc signed and lacks Apple notarization. The Windows setup lacks a publisher signature.

* On Apple Silicon, drag OpenBoard Teacher into Applications. The build uses Qt 6.9.3 and the runtime from OpenBoard 1.7.7.
* On Windows x64, run the per-user setup. It uses Qt 6.8.3, Visual Studio 2022 and the pinned OpenBoard dependencies. Setup does not replace stock OpenBoard.
* Install LibreOffice in its standard location for Word, PowerPoint and Excel. PDF import works independently. On Windows, Discard uses a temporary copy of the active lesson on the library drive. Allow space for one extra lesson.
* Public builds include the chemistry catalogue with links to the original exam-board PDFs. Local installations can add the privately prepared offline sheets described in TEACHER.md.
* Before teaching, check PDFs, pen input, Fit Width, manual save, autosave, Discard and reopen with a sample lesson. Test tablet mapping on each machine.

For a local build, reproduce the workflow in an empty workspace with the repository checked out as src. Use a clean disposable Mac runner for mac.sh because it stages stock OpenBoard in Applications. Run windows.ps1 in a Visual Studio x64 developer shell with GITHUB_RUN_NUMBER and RUNNER_TEMP set. The dependency checkout must be beside src.

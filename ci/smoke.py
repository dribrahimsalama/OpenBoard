"""Start a freshly installed Teacher and check PDF import on a clean CI runner."""
import os
from pathlib import Path
import subprocess
import sys
import time


def fixture(path):
    # A synthetic 12-page PDF keeps private lessons out of CI.
    kids = " ".join(f"{n} 0 R" for n in range(3, 15))
    content = "0.2 0.6 0.8 rg 10 10 180 100 re f"
    objects = ["<< /Type /Catalog /Pages 2 0 R >>",
               f"<< /Type /Pages /Count 12 /Kids [{kids}] >>"]
    objects.extend(["<< /Type /Page /Parent 2 0 R /Resources << >> "
                    "/MediaBox [0 0 200 200] /Contents 15 0 R >>"] * 12)
    objects.append(f"<< /Length {len(content)} >>\nstream\n{content}\nendstream")
    body = "%PDF-1.4\n"
    offsets = ["0000000000 65535 f "]
    for i, obj in enumerate(objects, 1):
        offsets.append(f"{len(body):010d} 00000 n ")
        body += f"{i} 0 obj\n{obj}\nendobj\n"
    start = len(body)
    body += f"xref\n0 {len(offsets)}\n" + "\n".join(offsets)
    body += f"\ntrailer\n<< /Size {len(offsets)} /Root 1 0 R >>\nstartxref\n{start}\n%%EOF\n"
    path.write_bytes(body.encode("ascii"))


def main():
    exe = Path(sys.argv[1]).resolve(strict=True)
    if len(sys.argv) == 3:
        library = Path(sys.argv[2]).resolve()
    else:
        if os.environ.get("GITHUB_ACTIONS") != "true":
            raise RuntimeError("Use an isolated test library outside CI")
        root = (Path(os.environ["LOCALAPPDATA"]) if os.name == "nt"
                else Path.home() / "Library/Application Support")
        library = root / "OpenBoard Teacher"
    pdf = Path.cwd() / "Teacher import test.pdf"
    fixture(pdf)
    env = os.environ.copy()
    for key in ["DYLD_FRAMEWORK_PATH", "QT_PLUGIN_PATH", "QML2_IMPORT_PATH", "QML_IMPORT_PATH"]:
        env.pop(key, None)
    if os.name == "nt":
        env["PATH"] = os.environ["SystemRoot"] + r"\System32;" + os.environ["SystemRoot"]
    before = set((library / "document").glob("*/page011.svg"))
    app = subprocess.Popen([str(exe), str(pdf)], cwd=exe.parent, env=env)
    try:
        for _ in range(90):
            if app.poll() is not None:
                raise RuntimeError(f"Early exit {app.returncode}")
            for page in set((library / "document").glob("*/page011.svg")) - before:
                if all((page.parent / f"page{i:03d}.svg").is_file() for i in range(12)):
                    time.sleep(3)
                    if app.poll() is None:
                        print("Installed Teacher launched and imported all 12 PDF pages")
                        return
            time.sleep(1)
        raise RuntimeError(f"PDF import incomplete under {library}")
    finally:
        if app.poll() is None:
            app.kill()
        app.wait()


if __name__ == "__main__":
    main()

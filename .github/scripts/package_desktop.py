"""Package OmniFile desktop artifacts (portable archives, installers, deb, rpm, AppImage)."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import zipfile

from verify_native import verify_binary


REPO_ROOT = Path(__file__).resolve().parents[2]
APP_CMAKE = REPO_ROOT / "CMakeLists.txt"

PLATFORMS = ("linux-x86_64", "linux-arm64", "windows-x86_64", "macos-arm64", "macos-x86_64")


def read_app_version():
    text = APP_CMAKE.read_text(encoding="utf-8")
    match = re.search(r"project\(\s*OmniFile\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)\b", text)
    if not match:
        raise RuntimeError(f"Could not find OmniFile VERSION in {APP_CMAKE}")
    return match.group(1)


def require_file(path):
    if not path.is_file() or path.stat().st_size == 0:
        raise RuntimeError(f"Missing or empty file: {path}")
    return path


def find_single(directory, pattern):
    matches = sorted(directory.rglob(pattern))
    files = [path for path in matches if path.is_file()]
    if len(files) != 1:
        raise RuntimeError(f"Expected 1 file matching {pattern} in {directory}, found {files}")
    return require_file(files[0])


def run_huxerui_package(platform, extra_args=()):
    cmd = ["huxerui", "package", platform, "--config", "release", *extra_args]
    print(f"+ {' '.join(cmd)} (cwd={REPO_ROOT})", flush=True)
    subprocess.run(cmd, cwd=REPO_ROOT, check=True)


def copy_legal_files(destination_dir):
    for name in ("LICENSE", "THIRD_PARTY_NOTICES"):
        src = require_file(REPO_ROOT / name)
        shutil.copy2(src, destination_dir / name)


def create_tar_xz(source_dir, archive_path, arc_prefix):
    archive_path.parent.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive_path, "w:xz") as tar:
        tar.add(source_dir, arcname=arc_prefix)
    require_file(archive_path)


def create_zip(source_dir, archive_path, arc_prefix):
    archive_path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for path in sorted(source_dir.rglob("*")):
            rel = path.relative_to(source_dir)
            arcname = str(Path(arc_prefix) / rel)
            if path.is_dir():
                continue
            zf.write(path, arcname)
    require_file(archive_path)


def package_linux(dist_dir, version, target):
    deb_arch, rpm_arch = ("arm64", "aarch64") if target == "linux-arm64" else ("amd64", "x86_64")
    linux_dist = REPO_ROOT / "dist" / "linux"

    # 1. AppImage
    run_huxerui_package("linux", ["-f", "appimage"])
    appimage = find_single(linux_dist, "*.AppImage")
    target_appimage = dist_dir / f"OmniFile-{version}-{target}.AppImage"
    verify_binary(target, appimage)
    shutil.copy2(appimage, target_appimage)
    target_appimage.chmod(target_appimage.stat().st_mode | 0o111)

    # Portable tar.xz from the staged AppDir produced during AppImage packaging
    appdir_candidates = [
        REPO_ROOT / ".huxerui" / "package" / "linux" / "release" / "staging",
        REPO_ROOT / ".huxerui" / "package" / "linux" / "release" / "AppDir",
    ]
    staging = next((d for d in appdir_candidates if d.is_dir() and (d / "usr" / "bin" / "OmniFile").is_file()), None)
    if staging is None:
        # Reuse the AppImage payload; its system-library and ABI requirements still apply.
        import tempfile
        with tempfile.TemporaryDirectory(prefix="freeide-portable-") as tmp:
            subprocess.run([str(target_appimage), "--appimage-extract"], cwd=tmp, check=True)
            extracted = Path(tmp) / "squashfs-root"
            verify_binary(target, extracted / "usr" / "bin" / "OmniFile")
            copy_legal_files(extracted)
            create_tar_xz(extracted, dist_dir / f"OmniFile-{version}-{target}.tar.xz", f"OmniFile-{version}-{target}")
    else:
        verify_binary(target, staging / "usr" / "bin" / "OmniFile")
        copy_legal_files(staging)
        create_tar_xz(staging, dist_dir / f"OmniFile-{version}-{target}.tar.xz", f"OmniFile-{version}-{target}")

    # 2. deb
    run_huxerui_package("linux", ["-f", "deb"])
    deb = find_single(linux_dist, "*.deb")
    if subprocess.check_output(["dpkg-deb", "-f", deb, "Architecture"], text=True).strip() != deb_arch:
        raise RuntimeError(f"Unexpected Debian architecture for {target}")
    shutil.copy2(deb, dist_dir / f"OmniFile-{version}-linux-{deb_arch}.deb")

    # 3. rpm
    run_huxerui_package("linux", ["-f", "rpm"])
    rpm = find_single(linux_dist, "*.rpm")
    if subprocess.check_output(["rpm", "-qp", "--qf", "%{ARCH}", rpm], text=True).strip() != rpm_arch:
        raise RuntimeError(f"Unexpected RPM architecture for {target}")
    shutil.copy2(rpm, dist_dir / f"OmniFile-{version}-linux-{rpm_arch}.rpm")


def package_windows(dist_dir, version):
    win_dist = REPO_ROOT / "dist" / "windows"
    run_huxerui_package("windows")

    # 1. Windows EXE installer (WiX Burn Setup)
    setup_exe = find_single(win_dist, "*.exe")
    shutil.copy2(setup_exe, dist_dir / f"OmniFile-{version}-windows-x86_64-setup.exe")

    # 2. Windows portable ZIP
    staging = REPO_ROOT / ".huxerui" / "package" / "windows" / "release" / "staging"
    if not (staging / "OmniFile.exe").is_file():
        raise RuntimeError(f"Expected staged Windows portable directory at {staging}")
    verify_binary("windows-x86_64", staging / "OmniFile.exe")
    copy_legal_files(staging)
    create_zip(staging, dist_dir / f"OmniFile-{version}-windows-x86_64.zip", f"OmniFile-{version}-windows-x86_64")


def package_macos(dist_dir, version, target):
    mac_dist = REPO_ROOT / "dist" / "macos"
    run_huxerui_package("macos")

    # 1. macOS DMG
    dmg = find_single(mac_dist, "*.dmg")
    shutil.copy2(dmg, dist_dir / f"OmniFile-{version}-{target}.dmg")

    # 2. macOS portable tar.xz (.app bundle)
    staging = REPO_ROOT / ".huxerui" / "package" / "macos" / "release" / "staging"
    app_bundle = staging / "OmniFile.app"
    if not app_bundle.is_dir():
        raise RuntimeError(f"Expected staged OmniFile.app at {app_bundle}")
    verify_binary(target, app_bundle / "Contents" / "MacOS" / "OmniFile")
    import tempfile
    with tempfile.TemporaryDirectory(prefix="freeide-macos-tar-") as tmp:
        bundle_root = Path(tmp) / f"OmniFile-{version}-{target}"
        bundle_root.mkdir(parents=True)
        shutil.copytree(app_bundle, bundle_root / "OmniFile.app", symlinks=True)
        copy_legal_files(bundle_root)
        create_tar_xz(bundle_root, dist_dir / f"OmniFile-{version}-{target}.tar.xz", f"OmniFile-{version}-{target}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=PLATFORMS)
    parser.add_argument("--dist", default=str(REPO_ROOT / "dist"))
    args = parser.parse_args()

    version = read_app_version()
    dist_dir = Path(args.dist)
    dist_dir.mkdir(parents=True, exist_ok=True)

    if args.platform.startswith("linux-"):
        package_linux(dist_dir, version, args.platform)
    elif args.platform == "windows-x86_64":
        package_windows(dist_dir, version)
    elif args.platform.startswith("macos-"):
        package_macos(dist_dir, version, args.platform)

    print("Packaged artifacts:")
    for path in sorted(dist_dir.iterdir()):
        if path.is_file():
            digest = hashlib.file_digest(path.open("rb"), "sha256").hexdigest()
            print(f"  {path.name} ({path.stat().st_size} bytes, sha256={digest[:12]}...)")


if __name__ == "__main__":
    main()

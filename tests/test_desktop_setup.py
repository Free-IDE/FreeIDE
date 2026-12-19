"""Exercise the desktop SDK installer offline using disposable archives."""

import hashlib
import io
import os
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile
import unittest

SCRIPTS = Path(__file__).resolve().parents[1] / ".github" / "scripts"


@unittest.skipUnless(os.name == "posix", "Git Bash path translation is checked on the Windows runner")
class DesktopSetup(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="runner temp ")
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.env = dict(os.environ, RUNNER_TEMP=str(self.root), GITHUB_ENV=str(self.root / "env"),
                        GITHUB_PATH=str(self.root / "path"), PATH=f"{self.root}:{os.environ['PATH']}")
        self.payload = self.root / "release.tar.gz"
        source = (SCRIPTS / "setup_huxerui.sh").read_text()
        version = re.search(r"^version=(.+)$", source, re.M)[1]
        with tarfile.open(self.payload, "w:gz") as archive:
            for name, data in (("include/huxerui/huxerui.h", b"// header"),
                               ("bin/huxerui", f"#!/bin/sh\necho huxerui {version}\n".encode())):
                entry = tarfile.TarInfo(f"sdk-root/{name}")
                entry.size, entry.mode = len(data), 0o755
                archive.addfile(entry, io.BytesIO(data))
        digest = hashlib.sha256(self.payload.read_bytes()).hexdigest()
        self.script = self.root / "install.sh"
        self.script.write_text(re.sub(r"(linux-(?:arm64|x86_64)\).*?digest=)[a-f0-9]{64}", rf"\g<1>{digest}", source))
        self.stub("curl", """
while [ "$1" != --output ]; do shift; done
echo fetch >> "$RUNNER_TEMP/calls"
cp "$RUNNER_TEMP/release.tar.gz" "$2"
""")

    def stub(self, name, body):
        script = self.root / name
        script.write_text("#!/bin/sh\nset -eu\n" + body)
        script.chmod(0o755)

    def install(self, *args):
        return subprocess.run(["bash", str(self.script), *args], env=self.env,
                              capture_output=True, text=True, timeout=10)

    def test_restore_and_repair(self):
        for attempt in range(3):
            if attempt == 2:
                cached, = (self.root / "freeide-downloads").iterdir()
                cached.write_bytes(b"truncated")
            result = self.install("linux-x86_64", "test")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual((self.root / "calls").read_text().count("fetch"), (1, 1, 2)[attempt])
        for entry, path in zip((self.root / "env").read_text().splitlines(),
                               (self.root / "path").read_text().splitlines(), strict=True):
            self.assertEqual(entry, "HUXERUI_HOME=" + str(Path(path).parent))
            self.assertTrue((Path(path) / "huxerui").is_file())

    def test_bad_download_is_neither_cached_nor_activated(self):
        self.payload.write_bytes(b"broken")
        result = self.install("linux-x86_64", "test")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("FAILED", result.stdout)
        self.assertFalse(any((self.root / "freeide-downloads").iterdir()))
        self.assertFalse((self.root / "env").exists())

    def test_linux_targets_use_distinct_native_sdk_archives(self):
        for target in ("linux-arm64", "linux-x86_64"):
            result = self.install(target, "plugin")
            self.assertEqual(result.returncode, 0, result.stderr)
        downloads = self.root / "freeide-downloads"
        self.assertEqual(len(list(downloads.glob("*linux-aarch64.tar.gz"))), 1)
        self.assertEqual(len(list(downloads.glob("*linux-x86_64.tar.gz"))), 1)

    def test_unknown_host_stops_before_download(self):
        self.assertNotEqual(self.install("unknown").returncode, 0)
        self.assertFalse((self.root / "calls").exists())

    def test_linux_dependency_profiles(self):
        self.stub("sudo", 'echo "$@" >> "$RUNNER_TEMP/apt"\n')
        for profile in ("package", "test", "html", "plugin"):
            log = self.root / "apt"
            log.write_text("")
            subprocess.run(["bash", str(SCRIPTS / "setup_linux.sh"), profile], env=self.env, check=True)
            packages = log.read_text().split()
            self.assertEqual("xvfb" in packages, profile == "test")
            self.assertEqual("rpm" in packages, profile == "package")
            self.assertEqual("libwebkitgtk-6.0-dev" in packages, profile in ("test", "package"))
            self.assertEqual("libxml2-dev" in packages, profile == "html")

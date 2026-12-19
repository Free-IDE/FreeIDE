import io
import sys
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / ".github/scripts"))
from verify_native import verify_header, verify_plugin


class NativeArchitecture(unittest.TestCase):
    def test_mislabeled_plugin_fails_even_when_archive_path_matches(self):
        archive = io.BytesIO()
        with zipfile.ZipFile(archive, "w") as bundle:
            bundle.writestr("targets/linux-aarch64-gnu/plugin.so", b"\x7fELF\x02\x01" + bytes(12) + b"\x3e\0")
        with self.assertRaisesRegex(ValueError, "linux-arm64"):
            verify_plugin("linux-arm64", archive)

    def test_thin_macos_architectures(self):
        for arch, cpu in (("arm64", 12), ("x86_64", 7)):
            data = b"\xcf\xfa\xed\xfe" + bytes([cpu, 0, 0, 1]) + bytes(56)
            verify_header("macos-" + arch, io.BytesIO(data))
            with self.assertRaises(ValueError):
                verify_header("linux-" + arch, io.BytesIO(data))

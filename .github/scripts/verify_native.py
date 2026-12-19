"""Check the machine type in desktop executables and bundled native plugins."""

from pathlib import Path
import sys
import zipfile


def verify_header(target, stream):
    header = stream.read(64)
    system, arch = target.split("-", 1)
    if system == "linux":
        valid = (header.startswith(b"\x7fELF\x02\x01") and
                 int.from_bytes(header[18:20], "little") == {"arm64": 183, "x86_64": 62}[arch])
    elif system == "macos":
        valid = (header.startswith(b"\xcf\xfa\xed\xfe") and
                 int.from_bytes(header[4:8], "little") == {"arm64": 0x100000C, "x86_64": 0x1000007}[arch])
    elif system == "windows":
        stream.seek(int.from_bytes(header[60:64], "little"))
        valid = (header.startswith(b"MZ") and stream.read(6) == b"PE\0\0\x64\x86" and arch == "x86_64")
    else:
        raise ValueError(f"Unsupported target {target}")
    if not valid:
        raise ValueError(f"Unexpected binary architecture for {target}")


def verify_binary(target, path):
    with path.open("rb") as stream:
        verify_header(target, stream)


def verify_plugin(target, path):
    with zipfile.ZipFile(path) as bundle:
        plugins = [name for name in bundle.namelist()
                   if Path(name).name in {"plugin.so", "plugin.dll", "plugin.dylib"}]
        if len(plugins) != 1:
            raise ValueError(f"Expected one native plugin in {path}")
        with bundle.open(plugins[0]) as stream:
            verify_header(target, stream)


if __name__ == "__main__":
    verify_plugin(sys.argv[1], Path(sys.argv[2]))

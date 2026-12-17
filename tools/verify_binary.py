"""Verify this Windows x64 DLL without calling LoadPlugin. Python stdlib only."""
import argparse
import ctypes as C
from ctypes import wintypes as W
import json
from pathlib import Path
import struct


def verify(dll, config, version):
    raw = dll.read_bytes()
    pe = struct.unpack_from("<I", raw, 0x3c)[0]
    assert raw[pe:pe + 4] == b"PE\0\0"
    machine, count = struct.unpack_from("<HH", raw, pe + 4)
    assert machine == 0x8664
    optional_size = struct.unpack_from("<H", raw, pe + 20)[0]
    opt = pe + 24
    assert struct.unpack_from("<H", raw, opt)[0] == 0x20b
    sections = []
    for i in range(count):
        vs, va, size, offset = struct.unpack_from("<IIII", raw, opt + optional_size + i * 40 + 8)
        sections.append((va, max(vs, size), offset))

    def at(rva):
        for va, size, offset in sections:
            if va <= rva < va + size:
                return offset + rva - va
        raise ValueError("Invalid image RVA")

    def string(rva):
        pos = at(rva)
        return raw[pos:raw.index(b"\0", pos)].decode("ascii")

    exports_rva, _ = struct.unpack_from("<II", raw, opt + 112)
    export = at(exports_rva)
    functions, names_count, _, names, _ = struct.unpack_from("<IIIII", raw, export + 20)
    exports = {string(struct.unpack_from("<I", raw, at(names) + i * 4)[0]) for i in range(names_count)}
    assert functions == names_count == 3
    assert exports == {"D2RLoaderGetPluginInfo", "D2RLoaderLoadPlugin", "D2RLoaderUnloadPlugin"}
    imports_rva, _ = struct.unpack_from("<II", raw, opt + 120)
    imports = []
    cursor = at(imports_rva)
    while any(raw[cursor:cursor + 20]):
        imports.append(string(struct.unpack_from("<I", raw, cursor + 12)[0]))
        cursor += 20
    assert not any(name.lower().startswith(("ucrtbased", "vcruntime140d", "msvcp140d", "msvcrtd")) for name in imports)

    kernel = C.WinDLL("kernel32", use_last_error=True)
    kernel.LoadLibraryExW.argtypes = [W.LPCWSTR, W.HANDLE, W.DWORD]
    kernel.LoadLibraryExW.restype = W.HMODULE
    kernel.FindResourceW.argtypes = [W.HMODULE, C.c_void_p, C.c_void_p]
    kernel.FindResourceW.restype = W.HANDLE
    kernel.LoadResource.argtypes = [W.HMODULE, W.HANDLE]
    kernel.LoadResource.restype = W.HANDLE
    kernel.LockResource.argtypes = [W.HANDLE]
    kernel.LockResource.restype = C.c_void_p
    kernel.SizeofResource.argtypes = [W.HMODULE, W.HANDLE]
    kernel.SizeofResource.restype = W.DWORD
    kernel.FreeLibrary.argtypes = [W.HMODULE]
    handle = kernel.LoadLibraryExW(str(dll), None, 2)
    assert handle
    try:
        def resource(number):
            found = kernel.FindResourceW(handle, number, 10)
            assert found
            data = kernel.LoadResource(handle, found)
            return C.string_at(kernel.LockResource(data), kernel.SizeofResource(handle, found))
        assert resource(1001) == struct.pack("<I", 5)
        assert resource(1002) == config.read_bytes()
    finally:
        kernel.FreeLibrary(handle)

    version_api = C.WinDLL("version")
    version_api.GetFileVersionInfoSizeW.argtypes = [W.LPCWSTR, C.POINTER(W.DWORD)]
    version_api.GetFileVersionInfoW.argtypes = [W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p]
    version_api.VerQueryValueW.argtypes = [C.c_void_p, W.LPCWSTR, C.POINTER(C.c_void_p), C.POINTER(W.UINT)]
    ignored = W.DWORD()
    data = C.create_string_buffer(version_api.GetFileVersionInfoSizeW(str(dll), C.byref(ignored)))
    assert version_api.GetFileVersionInfoW(str(dll), 0, len(data), data)

    def query(key):
        ptr, size = C.c_void_p(), W.UINT()
        assert version_api.VerQueryValueW(data, key, C.byref(ptr), C.byref(size))
        return ptr, size.value
    ptr, _ = query("\\")
    fixed = (W.DWORD * 13).from_address(ptr.value)
    major, minor, patch = map(int, version.split("."))
    assert fixed[0] == 0xfeef04bd and not fixed[7] & 1
    assert fixed[2] == fixed[4] == major << 16 | minor
    assert fixed[3] == fixed[5] == patch << 16
    for name, expected in {"Author": "MadMike", "CompanyName": "MadMike", "FileVersion": version, "ProductVersion": version}.items():
        ptr, _ = query("\\StringFileInfo\\040904b0\\" + name)
        assert C.wstring_at(ptr) == expected

    class Info(C.Structure):
        _fields_ = [("size", C.c_uint32), ("abi", C.c_uint32)] + [(s, C.c_char_p) for s in ("id", "name", "version", "author", "description")] + [("flags", C.c_uint32), ("reserved", C.c_uint32 * 4)]
    library = C.WinDLL(str(dll))
    library.D2RLoaderGetPluginInfo.restype = C.POINTER(Info)
    info = library.D2RLoaderGetPluginInfo().contents
    assert info.size == C.sizeof(Info) and info.abi == 5 and not any(info.reserved)
    assert info.id == b"character-rotation" and info.name == b"Character Rotation"
    assert info.author == b"MadMike" and info.version.decode() == version
    return {"status": "passed", "architecture": "x64", "version": version, "author": "MadMike", "abi": 5, "exports": sorted(exports), "imports": imports, "debug_flag": False, "embedded_config_matches": True, "plugin_load_called": False}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dll", type=Path, required=True)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    result = verify(args.dll.resolve(), args.config, args.version)
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result))

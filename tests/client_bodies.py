"""Read client-side ragdoll state from a running sfm.exe via dbghelp and client.pdb (read-only).

Requires Windows and pywin32.
"""
from __future__ import annotations

import ctypes
import itertools
import struct
from ctypes import wintypes as w
from pathlib import Path

import win32api
import win32process

CLASSES = ("C_ClientRagdoll", "C_TFRagdoll", "C_PortalRagdoll")
PAGE = 0x1000
PROCESS_READ = 0x0410  # query information, read memory
# dbghelp's IMAGEHLP_SYMBOL_TYPE_INFO and SymTagEnum values used here
TI_SYMTAG, TI_NAME, TI_LENGTH, TI_TYPE, TI_CHILDREN, TI_OFFSET, TI_CHILD_COUNT = 0, 1, 2, 4, 7, 10, 13
TAG_DATA, TAG_BASE_CLASS = 7, 18
UNDECORATED = 0x2
_sessions = itertools.count(0x5F0000, 4)  # any unique value is a dbghelp session handle


class _Symbol(ctypes.Structure):
    _fields_ = [("size_of_struct", w.ULONG), ("type_index", w.ULONG), ("reserved", ctypes.c_ulonglong * 2),
                ("index", w.ULONG), ("size", w.ULONG), ("mod_base", ctypes.c_ulonglong), ("flags", w.ULONG),
                ("value", ctypes.c_ulonglong), ("address", ctypes.c_ulonglong), ("register", w.ULONG),
                ("scope", w.ULONG), ("tag", w.ULONG), ("name_len", w.ULONG), ("max_name_len", w.ULONG),
                ("name", ctypes.c_char * 1024)]

    def __init__(self):
        super().__init__(size_of_struct=88, max_name_len=1023)


class _Children(ctypes.Structure):
    _fields_ = [("count", w.ULONG), ("start", w.ULONG), ("ids", w.ULONG * 4096)]


class Bodies:
    def __init__(self, pid: int, client: Path):
        if not client.with_suffix(".pdb").is_file():
            raise RuntimeError(f"no {client.with_suffix('.pdb')}: run scripts/stage.py")
        self.handle = win32api.OpenProcess(PROCESS_READ, False, pid)
        self.process = w.HANDLE(int(self.handle))
        self.base = next(m for m in win32process.EnumProcessModulesEx(self.handle, 3)
                         if Path(win32process.GetModuleFileNameEx(self.handle, m)).resolve() == client.resolve())
        self.size = client.stat().st_size + (64 << 20)  # its zeroed data is not in the file
        self.kernel, self.dbg = ctypes.WinDLL("kernel32", use_last_error=True), ctypes.WinDLL("dbghelp", use_last_error=True)
        self.kernel.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]
        self.session, dbg, u64 = w.HANDLE(next(_sessions)), self.dbg, ctypes.c_ulonglong
        dbg.SymInitializeW.argtypes = [w.HANDLE, w.LPCWSTR, w.BOOL]
        dbg.SymLoadModuleExW.argtypes = [w.HANDLE, w.HANDLE, w.LPCWSTR, w.LPCWSTR, u64, w.DWORD, ctypes.c_void_p, w.DWORD]
        dbg.SymLoadModuleExW.restype = u64
        dbg.SymFromAddr.argtypes = [w.HANDLE, u64, ctypes.POINTER(u64), ctypes.POINTER(_Symbol)]
        dbg.SymFromName.argtypes = [w.HANDLE, ctypes.c_char_p, ctypes.POINTER(_Symbol)]
        dbg.SymGetTypeFromName.argtypes = [w.HANDLE, u64, ctypes.c_char_p, ctypes.POINTER(_Symbol)]
        dbg.SymGetTypeInfo.argtypes = [w.HANDLE, u64, w.ULONG, ctypes.c_int, ctypes.c_void_p]
        dbg.SymSetOptions(UNDECORATED)
        dbg.SymInitializeW(self.session, str(client.parent), False)
        # Loaded at the address the program has it at, so symbol and memory addresses agree.
        if not dbg.SymLoadModuleExW(self.session, None, str(client), None, self.base, self.size, None, 0):
            raise ctypes.WinError(ctypes.get_last_error())
        entities = _Symbol()
        if not dbg.SymFromName(self.session, b"s_EntityList", ctypes.byref(entities)):
            raise RuntimeError("client.pdb has no s_EntityList")
        self.entities, self.entities_size = entities.address, max(entities.size, 0x40000)
        self.entity, self.ragdoll = self._layout("C_BaseAnimating"), self._layout("CRagdoll")
        self.vtables: dict[int, str] = {}

    # -- symbols -------------------------------------------------------------------------------
    def _info(self, type_id: int, what: int, kind=w.DWORD):
        value = kind()
        ok = self.dbg.SymGetTypeInfo(self.session, self.base, type_id, what, ctypes.byref(value))
        return value.value if ok else None

    def _layout(self, name: str) -> dict[str, int]:
        symbol = _Symbol()
        if not self.dbg.SymGetTypeFromName(self.session, self.base, name.encode(), ctypes.byref(symbol)):
            raise RuntimeError(f"client.pdb has no {name}")
        return self._members(symbol.type_index, 0, {})

    def _members(self, type_id: int, at: int, out: dict[str, int]) -> dict[str, int]:
        children = _Children(count=min(self._info(type_id, TI_CHILD_COUNT) or 0, 4096))
        self.dbg.SymGetTypeInfo(self.session, self.base, type_id, TI_CHILDREN, ctypes.byref(children))
        for child in children.ids[:children.count]:
            tag, offset = self._info(child, TI_SYMTAG), self._info(child, TI_OFFSET)
            if offset is None:
                continue
            if tag == TAG_BASE_CLASS:
                self._members(self._info(child, TI_TYPE), at + offset, out)
            elif tag == TAG_DATA and (name := self._info(child, TI_NAME, ctypes.c_void_p)):
                out[ctypes.wstring_at(name)] = at + offset
        return out

    def _class_of(self, address: int) -> str:
        """The class whose vtable the object at ``address`` starts with."""
        raw = self._read(address, 8)
        vtable = struct.unpack("<Q", raw)[0] if raw else 0
        if not self.base <= vtable < self.base + self.size:
            return ""
        if vtable not in self.vtables:
            symbol, offset = _Symbol(), ctypes.c_ulonglong()
            found = self.dbg.SymFromAddr(self.session, vtable, ctypes.byref(offset), ctypes.byref(symbol))
            self.vtables[vtable] = symbol.name.decode(errors="replace").split("::")[0] if found else ""
        return self.vtables[vtable]

    # -- memory --------------------------------------------------------------------------------
    def _read(self, address: int, size: int) -> bytes | None:
        buffer = ctypes.create_string_buffer(size)
        return buffer.raw if self.kernel.ReadProcessMemory(self.process, address, buffer, size, None) else None

    def _pointer(self, address: int) -> int:
        raw = self._read(address, 8)
        return struct.unpack("<Q", raw)[0] if raw else 0

    def origins(self) -> list[tuple[float, float, float]]:
        """The position of every body that has physics, in world units."""
        table = b"".join(self._read(self.entities + at, PAGE) or bytes(PAGE)
                         for at in range(0, self.entities_size, PAGE))
        found = {}
        for address in set(struct.unpack(f"<{len(table) // 8}Q", table)):
            if not 0x10000 < address < 1 << 47 or address & 7 or self._class_of(address) not in CLASSES:
                continue
            ragdoll = self._pointer(address + self.entity["m_pRagdoll"])
            if ragdoll and self._class_of(ragdoll) == "CRagdoll":
                raw = self._read(ragdoll + self.ragdoll["m_origin"], 12)
                if raw:
                    found[ragdoll] = struct.unpack("<3f", raw)
        return sorted(found.values())

    def close(self) -> None:
        self.dbg.SymCleanup(self.session)
        self.handle.Close()

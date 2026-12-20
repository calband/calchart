#!/usr/bin/env python3
"""Verify that a Windows executable works without its original resource folders."""

import ctypes
from ctypes import wintypes
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time


def has_main_window(process_id):
    user32 = ctypes.windll.user32
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user32.IsWindowVisible.argtypes = [wintypes.HWND]
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user32.EnumWindows.argtypes = [callback_type, wintypes.LPARAM]
    user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    found = []

    @callback_type
    def check_window(window, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(window, ctypes.byref(owner))
        if owner.value == process_id and user32.IsWindowVisible(window):
            title = ctypes.create_unicode_buffer(512)
            user32.GetWindowTextW(window, title, len(title))
            if title.value == "CalChart":
                found.append(window)
        return True

    if not user32.EnumWindows(check_window, 0):
        raise ctypes.WinError()
    return found[0] if found else None


def main():
    executable, helper = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="calchart-relocation-") as directory:
        root = Path(directory)
        relocated = root / "moved" / "CalChart.exe"
        relocated.parent.mkdir()
        shutil.copy2(executable, relocated)
        subprocess.run([helper, relocated], cwd=root, check=True, timeout=60)
        process = subprocess.Popen([relocated], cwd=root)
        window = None
        try:
            deadline = time.monotonic() + 45
            while time.monotonic() < deadline:
                if process.poll() is not None:
                    raise RuntimeError(f"Relocated CalChart exited early: {process.returncode}")
                window = has_main_window(process.pid)
                if window:
                    return
                time.sleep(0.5)
            raise RuntimeError("Relocated CalChart did not open its main window")
        finally:
            if window:
                ctypes.windll.user32.PostMessageW(window, 0x0010, 0, 0)  # WM_CLOSE
            try:
                process.wait(timeout=15)
            except subprocess.TimeoutExpired:
                process.terminate()
                process.wait(timeout=15)


if __name__ == "__main__":
    main()

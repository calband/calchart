---
title: CalChart User's Manual
version: 3.8
---

# Windows Installation

The Windows installer can be downloaded from:

[http://sourceforge.net/projects/calchart](http://sourceforge.net/projects/calchart)

Once downloaded, open the installer and follow the instructions.

The portable Windows release is a single `CalChart.exe`. It can be moved or
copied without moving a separate resources folder. CalChart extracts its
embedded resources to a temporary directory while running and normally removes
them when it exits. The temporary directory must be writable and may be left
behind if CalChart terminates unexpectedly.

The viewer requires the Microsoft Edge WebView2 Runtime. Like other Windows
applications, CalChart also requires the Windows system libraries used by its
build; a custom build using shared libraries may need additional DLLs.


Complete Soda runner (Wine 11 + FEX, ARM64EC) with every fix needed to run **Microsoft 365 / Office 2108** (Word, Excel, PowerPoint) on Ubuntu ARM64.

The fixes were developed and confirmed one by one on a Galaxy Tab S9 (Snapdragon 8 Gen 2). This package puts them together in one build, checked by the automated tests of the `office-bundle` job.

**Download `soda-office365-arm64.zip`**, unzip it and run `bash install.sh` (no arguments). It contains the runner `@NOME@`, the `windows.ui.dll` validated with Office 2108, all source patches and checksums. The `-symbols` file is only for debugging.

Full guide and installer (Ubuntu chroot, desktop, Office): https://github.com/inaciopestana/Office365_on_ARM64_Termux

Fixes on top of Soda 39 for Office (patches `*-office-01` to `*-office-14`, plus the earlier ones in the same folder):

| Component | What was wrong in Wine | What the user saw |
|---|---|---|
| `webservices` | an empty optional string came back as NULL | "OneDrive - Personal" missing in Save As |
| `webservices` | `WsReadChars` did not stop at the end of the element | "Can't access this folder right now" |
| `oledb32` | conversion from a by-reference source | crash opening a OneDrive file |
| `ole32` | flushed a read-only storage | crash opening a OneDrive file |
| `shell32`, `comdlg32` | file dialog did not support folders of shell extensions | rows without names in Browse / Save As |
| `windows.ui` | surface scroll and transform/parent animations ignored | page did not scroll (Office 2105) |
| `onlineid` | request failed when the sign-in bridge's queue was full | occasional warning triangle on the account |
| `dxgi` | no frame latency object for Direct3D 10/11 | the slide show of PowerPoint stayed white |
| `winex11` | the shadow windows of Office stayed above every other window, black without a compositor | a black frame around Office and over the other programs and the slide show |
| `dwrite` | letters fitted to the pixel grid, at a rounded size and position | visible steps in the curves of the letters, uneven spacing |
| `d2d1` | no antialiasing of shapes and large text, strokes did not follow curves, arcs were lines | jagged shapes and slide titles, curves drawn as straight lines |
| `win32u` | menus with old ClearType text (option `SmoothText`, set by the installer) | color fringes in the letters of menus and boxes |

Based on [Soda](https://github.com/bottlesdevs/wine) by the Bottles developers, Valve's Wine/Proton and [FEX-Emu](https://github.com/FEX-Emu/FEX). Wine is LGPL-2.1-or-later. No Microsoft files are included.

**Source:** commit [`@SHA@`](https://github.com/inaciopestana/soda_arm64/tree/@SHA@) of the branch `link-records-39-geometries`. The tag of this release only marks the default branch, so the automatic "Source code" files below are not the source of this build; all its patches are inside the zip (`patches.tar.xz`).

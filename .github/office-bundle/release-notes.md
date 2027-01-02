Complete Soda runner (Wine 11 + FEX, ARM64EC) with every fix needed to run **Office 365 (ARM64 hybrid, version 2108)**, that is Word, Excel and PowerPoint, on Ubuntu ARM64.

The fixes were developed and confirmed one by one on a Galaxy Tab S9 (Snapdragon 8 Gen 2). This package puts them together in one build, checked by the automated tests of the `office-bundle` job.

**Download `soda-office365-arm64.zip`**, unzip it and run `bash install.sh` (no arguments). It contains the runner `@NOME@`, the `windows.ui.dll` validated with that version, all source patches and checksums. The `-symbols` file is only for debugging.

Full guide and installer (Ubuntu chroot, desktop, Office): https://github.com/inaciopestana/Office365_on_ARM64_Termux

## Word checks its fonts without asking the server

New since `soda-office365-r10`: each time Word opens, it looks for the files of the 1,483 fonts of Microsoft's cloud catalog, one by one, before it shows its window. For each one, Wine opened the folder, listed it and closed it, with 4 requests to its server. Now a file with an exact name is found from its attributes, without the server, and with the same answer as before: **12 times faster** on ARM64 (0.097 → 0.008 ms each). On the tablet, that part of the opening of Word went from 1.1 s to about half. Patch `*-office-41`.

## PowerPoint opens in half the time

Since `soda-office365-r10`, measured on the tablet on 2 January 2027, from the click to the main window of PowerPoint: **9.4 → 4.8 s** (average of four openings before and three after).

When a window received the focus, Wine told every window of the desktop about the color palette, which only screens of 256 colors have, and waited up to 2 seconds for each answer. Two windows of PowerPoint do not answer while it opens: it stood still for 4 seconds, with the processor idle. Now Wine only does this on a screen with a palette, as Windows does. Word and Excel never had this wait. Patch `*-office-39`.

The three apps also gain 0.4 to 0.5 seconds of the processor: `d2d1` compiled its own shaders, always the same ones, in each program. Now it has them compiled. Patch `*-office-40`.

## Open and save in the file window of Ubuntu

Since `soda-office365-r9`: with `WINE_FILE_DIALOG` set to the path of a Unix program, *Open*, *Save As* and the choice of a folder are a window of that program, in the place of the one of Wine. The guide above brings one made with GTK, with the bookmarks of the file manager and the OneDrive folder: documents of Office are opened and saved straight in the cloud, with AutoSave and versions. Confirmed on the tablet on 1 January 2027, with files of the tablet and of OneDrive.

Wine still does the rest: types of files, extensions, *Tools* and the other buttons that Office adds. Without the variable, or if the program is missing or fails, the window of Wine is shown as before. Patch `*-office-38`; the program is in [`office/source/file-dialog`](https://github.com/inaciopestana/Office365_on_ARM64_Termux/tree/main/office/source/file-dialog).

## Fixes from the newer official Soda

Since `soda-office365-r8`: what matters to Office in the official Soda 11.0-40 to 11.0-43, thanks to the [Bottles developers](https://github.com/bottlesdevs/wine), adapted where it met the patches of this fork. In use on the tablet since 31 December 2026.

| Component | What was wrong | What it changes |
|---|---|---|
| `kernelbase` | a registry notification kept an address of a function that had already returned | by the code, this is the cause of Word crashing at some openings, in `AppVIsvSubsystems64.dll+0xC5574`; it is being followed on the tablet |
| `winex11` | a window update waited for a thread that was waiting for it | a freeze while opening |
| `ntdll` | a new program connected to a server that was closing | Office not opening right after everything was closed |
| `d2d1` | joining two shapes was not implemented | in the official Soda, Excel closed with a formula that refers to other cells |
| `win32u` | the hidden frame of maximized windows was drawn | a dark strip around maximized windows, and the pointer some pixels away from the place it showed |
| `dwrite` | the non-breaking hyphen and incomplete font families | missing characters |
| `winex11` | every program had the same window class | the taskbar tells programs apart |
| `ntdll` | valid security descriptors were refused | the private registry of Office was created empty; only a new installation of Office gains from it |
| `winex11` | a maximized window that a program restored came back as a normal one | opening a document while its program is minimized (found here, it is not in the official Soda) |

**Licence.** Earlier releases carried code, inherited from the official Soda 39, that told Office that its licence was always in a grace period. It was removed, as the official Soda did. Office gets its licence only from the Microsoft 365 account that signs in, as on Windows.

## The slide show of PowerPoint on two monitors

Since `soda-office365-r7`: the slides fill the external monitor, and the presenter view with the notes and the next slide stays on the main one. Choose **Automatic** (or the external monitor) in *Slide Show → Monitor*. Confirmed on the tablet with the second monitor of [this Termux:X11](https://github.com/inaciopestana/Office365_on_ARM64_Termux/blob/main/docs/02b-termux-x11-no-pinch.md#second-monitor). Before:

- opening the list *Monitor* froze PowerPoint for good;
- the presenter view was created on one monitor and jumped to the one with the pointer;
- programs were told that only the internal screen was in use, and not told when a monitor was plugged in or out.

## The icons have their colors

Since `soda-office365-r6`: about half of the colored icons of the ribbon and the menus were drawn in a single color, and the dotted lines of the border icons were only some loose dots. Office keeps these icons in color fonts that list them out of order, and Wine did not find 2,745 of the 5,520 in the main one. Now it finds all of them.

## Excel moves like Word and PowerPoint

Since `soda-office365-r5`: the ribbon and the File page of Excel now move like those of the other two. Wine always answered "off" when a program asked whether windows are animated (`SPI_GETANIMATION`), and Excel then turned all its own animations off. A change of tab in Excel now draws 39 frames instead of 4 or 5, the same as Word.

## Faster Office

Since `soda-office365-r4`. Measured on the tablet, before (`soda-office365-r3`) and after:

| | Word | Excel | PowerPoint |
|---|---|---|---|
| a page appears after the key | 72 → 51 ms | 78 → 52 ms | 308 → 230 ms |
| opening, until the window is calm | 18.0 → 14.4 s | 11.5 → 9.6 s | 16.0 → 14.9 s |
| processor time to open | 18.7 → 13.6 s | 10.4 → 7.4 s | 12.8 → 9.8 s |
| a typed letter appears | 42 → 34 ms | | |

What was slow (patches `*-office-15` to `*-office-21` and `fex-userpatches/`), with nothing changed in the looks or in the animations:

| Component | Cause |
|---|---|
| `dwrite` | each glyph measured or drawn ran the font's own programs again: up to 39% of the interface thread |
| `wined3d` | the interface thread waited for the GPU each time a shared picture changed hands: 32% of it in Word, about half in PowerPoint, while scrolling |
| `win32u`, `wineserver` | `GetWindow()` asked the server each time: 38% of Excel's interface thread while scrolling |
| `ntdll` | native calls between the DLLs of Office went through the x64 emulator: 138 ns instead of 2 |
| FEX | from native to x64 code, the block cache was not used: 135 ns instead of 15 |

To go back, the releases [`soda-office365-r10`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r10), [`soda-office365-r9`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r9), [`soda-office365-r8`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r8), [`soda-office365-r7`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r7) and [`soda-office365-r3`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r3) (from before the work on speed) stay available.

## Fixes

On top of Soda 39 for Office (patches `*-office-01` to `*-office-14` and `*-office-22` to `*-office-38`, plus the earlier ones in the same folder):

The ones of `r8` are in the table above.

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
| `dwrite` | the colors of a glyph were not found in fonts that list them out of order | half of the icons without color, border icons without their dotted lines |
| `win32u` | the animation of windows was always reported as off | no animations in Excel |
| `win32u` | menus with old ClearType text (option `SmoothText`, set by the installer) | color fringes in the letters of menus and boxes |
| `uiautomationcore` | an event could be added twice to its list, and raising it never ended | PowerPoint froze when the list of monitors was opened |
| `winex11` | a new full screen window with the maximized style did not tell its position | presenter view and slides on the same monitor |
| `win32u`, `winex11` | wrong answers about the layout and the kind of the monitors, and no notice when one was plugged in or out | PowerPoint did not see an external monitor as such |

Based on [Soda](https://github.com/bottlesdevs/wine) by the Bottles developers, Valve's Wine/Proton and [FEX-Emu](https://github.com/FEX-Emu/FEX). Wine is LGPL-2.1-or-later. No Microsoft files are included.

**Source:** commit [`@SHA@`](https://github.com/inaciopestana/soda_arm64/tree/@SHA@) of the branch `link-records-39-geometries`. The tag of this release only marks the default branch, so the automatic "Source code" files below are not the source of this build; all its patches are inside the zip (`patches.tar.xz`).

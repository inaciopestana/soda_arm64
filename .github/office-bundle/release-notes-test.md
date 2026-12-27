**This is a test version, not the recommended one.** For everyday use, take [`soda-office365-r7`](https://github.com/inaciopestana/soda_arm64/releases/tag/soda-office365-r7), which is what the [installer](https://github.com/inaciopestana/Office365_on_ARM64_Termux) uses.

It is `r7` plus fixes chosen from the official Soda 11.0-40 to 11.0-43 (thanks to the [Bottles developers](https://github.com/bottlesdevs/wine)), adapted where they met the Office patches of this fork. The automated tests of the `office-bundle` job pass. It has **not** been confirmed yet with Office 365 (ARM64 hybrid, version 2108) on the tablet.

| Component | What was wrong | What it should change |
|---|---|---|
| `kernelbase` | a registry notification kept an address of a function that had already returned | Word crashing at some openings, in `AppVIsvSubsystems64.dll+0xC5574` |
| `winex11` | a window update waited for a thread that was waiting for it | freeze while opening |
| `ntdll` | a new program connected to a server that was closing | Office not opening right after everything was closed |
| `d2d1` | joining two shapes was not implemented | Excel closing with a formula that refers to other cells |
| `win32u` | the hidden frame of maximized windows was drawn | dark strip around maximized windows; the pointer hit a few pixels away |
| `winex11` | a maximized window that a program restored came back as a normal one | opening a document while its program is minimized (found here, not in the official Soda) |
| `dwrite` | non-breaking hyphen and incomplete font families | missing characters |
| `winex11` | every program had the same window class | the taskbar tells programs apart |
| `ntdll` | valid security descriptors were refused | the private registry of Office was created empty; only a new installation of Office gains from it |

**Licensing:** the code that told Office its license was always in a grace period was removed, as in the official Soda. Office gets its license only from the Microsoft 365 account that signs in, as on Windows.

Runner: `@NOME@`. Source: commit `@SHA@`, patches `*-office-27` to `*-office-37` in `wine-tkg-userpatches`. The runner installs beside the others and does not replace them.

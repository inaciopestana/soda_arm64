Soda ARM64 for Office 365 (Wine 11 + FEX, ARM64EC)

  bash install.sh          installs the runner; no arguments needed

Contents
  @NOME@.tar.xz   the complete runner
  windows.ui.2108.dll     windows.ui from the earlier build d41f80e, the one validated with Office 2108
                          (installed as share/office365/windows.ui.2108.dll; the runner's own windows.ui is the new one)
  patches.tar.xz          every source patch applied to Valve's Wine (@WINE@) and to FEX-Emu
  SHA256SUMS

Built by GitHub Actions from https://github.com/inaciopestana/soda_arm64, commit @SHA@.
Based on Soda, by the Bottles developers (https://github.com/bottlesdevs/wine), on Valve's Wine and Proton, and on FEX-Emu.
Wine is distributed under the LGPL 2.1 or later; FEX-Emu under the MIT license.
How to install Office with it: https://github.com/inaciopestana/Office365_on_ARM64_Termux

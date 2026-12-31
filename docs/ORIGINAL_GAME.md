# Bring your own game

Supply a legally obtained MechWarrior (1989 DOS) installation using
`src/Run-MechWarrior.ps1 -GameDirectory PATH`, or place it in the ignored
`assets/original-game` directory.

The port includes the launcher, EGA overlay, campaign and combat. Building
and playing require none of the DOS executables. You can omit `MW.EXE`,
`MW_EGA.EXE`, `MW_MAIN.EXE` and `BTECH.EXE`. Keep the original resource
files, including `BTECHSND.SND`, the `.MUS` tracks and the `6X6.FNT` and
`FOX88.FNT` fonts. No installation is bundled.

The two tested DOS installations each supplied 120 resource files. Keep
the complete set from your edition. This inventory covers the files used
for testing and does not establish the minimum set for every campaign.

| Resources | Files |
| --- | ---: |
| Picture banks (`.BIN`), bitmaps (`.BMP`) and screens (`.SCR`) | 8, 17, 5 |
| Fonts (`.FNT`) and palettes (`.PAL`) | 4, 4 |
| Terrain and worlds (`.GRD`, `.WLD`) | 32 each |
| Tables and other data (`.TBL`, `.GI`, `.DAT`) | 10, 1, 1 |
| Music and sound (`.MUS`, `.SND`) | 5, 1 |

On Linux the loader tries the exact resource name first, then matches
ASCII letters without regard to case. Lowercase symlinks are unnecessary.

Saves, captures and logs go under ignored `local` directories rather than into
your original installation. Keep original media safe; test edited resources in
a private working copy. See [supported versions](SUPPORTED_VERSIONS.md).

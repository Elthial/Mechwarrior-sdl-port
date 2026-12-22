# Bring your own game

Supply a legally obtained MechWarrior (1989 DOS) installation using
`src/Run-MechWarrior.ps1 -GameDirectory PATH`, or place it in the ignored
`assets/original-game` directory.

The port includes the launcher, EGA overlay, campaign and combat. Building
and playing require none of the DOS executables. You can omit `MW.EXE`,
`MW_EGA.EXE`, `MW_MAIN.EXE` and `BTECH.EXE`. Keep the original resource
files, including `BTECHSND.SND`, the `.MUS` tracks and the `6X6.FNT` and
`FOX88.FNT` fonts. No installation is bundled.

Saves, captures and logs go under ignored `local` directories rather than into
your original installation. Keep original media safe; test edited resources in
a private working copy. See [supported versions](SUPPORTED_VERSIONS.md).

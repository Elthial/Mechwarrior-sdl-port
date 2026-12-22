# Bring your own game

Supply a legally obtained MechWarrior (1989 DOS) installation using
`src/Run-MechWarrior.ps1 -GameDirectory PATH`, or place it in the ignored
`assets/original-game` directory.

The launcher and EGA overlay are built into the port. You can omit `MW.EXE`
and `MW_EGA.EXE`. Keep `MW_MAIN.EXE` and `BTECH.EXE` alongside the original
resources, including the `6X6.FNT` and `FOX88.FNT` fonts. The port still reads
data from those two programs. No installation is bundled.

Saves, captures and logs go under ignored `local` directories rather than into
your original installation. Keep original media safe; test edited resources in
a private working copy. See [supported versions](SUPPORTED_VERSIONS.md).

# Bring your own game

Supply a legally obtained MechWarrior (1989 DOS) installation using
`src/Run-MechWarrior.ps1 -GameDirectory PATH`, or place it in the ignored
`assets/original-game` directory.

The launcher is built into the port. You can omit `MW.EXE` from the game
directory. Keep `MW_MAIN.EXE`, `MW_EGA.EXE` and `BTECH.EXE` alongside the
original resource files. The port still reads data from those three programs.
No installation is bundled.

Saves, captures and logs go under ignored `local` directories rather than into
your original installation. Keep original media safe; test edited resources in
a private working copy. See [supported versions](SUPPORTED_VERSIONS.md).

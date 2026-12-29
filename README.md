# LAVA Toolchain 0.1

A Windows-first LAVA toolchain prototype with its own file extensions, command
line tools, Windows icon, and Explorer associations. It uses an installed
OpenJDK JDK/runtime as its compiler and virtual-machine backend.

## Commands

```powershell
lavac.exe HelloLava.lava       # creates HelloLava.lavc
lava.exe HelloLava.lavc        # creates HelloLava.lav
lav.exe -run HelloLava.lav     # executes the .lav package
lavaw.exe HelloLava.lav        # executes without a console window
lconsole.exe -version          # OpenJDK console proxy
```

## Requirements

- Windows 10 or newer.
- MinGW-w64 / W64DevKit with `g++.exe` and `windres.exe` to build the tools.
- An installed OpenJDK JDK (including `java.exe`, `javaw.exe`, `javac.exe`,
  and `jar.exe`) to compile and run LAVA programs.
- Set `JAVA_HOME` to the JDK directory if Java tools are not already on PATH.

## Build

Run from PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\tools\build.ps1
```

Executables are written to `bin\`.

## Test

```powershell
.\tools\test-lava.ps1
```

The smoke test compiles the included `examples\HelloLava.lava`, packages it,
and runs it.

## Register Windows file types

After building:

```powershell
.\tools\register-filetypes.ps1
```

This registers `.lava`, `.lavc`, and `.lav` under the current Windows user
(HKCU), and assigns the LAVA icon. No administrator access is required.
To undo it:

```powershell
.\tools\unregister-filetypes.ps1
```

## Runtime discovery

Set `JAVA_HOME` or `LAVA_JAVA_HOME` to your OpenJDK installation. Individual
tool overrides are available: `LAVA_JAVAC`, `LAVA_JAR`, `LAVA_JAVA`, and
`LAVA_JAVAW`.

## Important status note

This is the first working bootstrap architecture, not yet a full OpenJDK fork.
The `.lava` source is currently Java-compatible syntax compiled by OpenJDK
`javac`. LAVA owns its `.lavc` and `.lav` formats and launchers. A true modified
OpenJDK VM/compiler fork would require separately obtaining, licensing,
modifying, and building OpenJDK source.

## Credits

- Project author: El Motasim Billah Cherrati
- AI Author/BEF (Backup Error Fixer): ChatGPT

OpenJDK is an independent upstream project. Its license notices and terms must
be preserved if its source or binaries are redistributed with LAVA.

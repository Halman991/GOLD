# GOLD 0.2.0-dev

## Bootstrap and Windows installer

- Native Windows C++17 bootstrap runtime. Python is not part of the GOLD toolchain.
- `buildgold.bat` builds the runtime, native graphical setup wizard, and native uninstaller with the installed Visual Studio C++ toolchain and static MSVC runtime.
- The setup wizard offers per-user, all-users (UAC elevation), and custom per-user installation scopes.
- The installer copies `gold.exe`, `gold.ico`, `goldtest.ico`, and `uninstall.exe), installs command wrappers, updates the matching PATH, registers selected file associations, and writes a Windows uninstall entry.
- The uninstaller removes GOLD's PATH entry, only the file associations still pointing to GOLD's ProgIDs, the uninstall registry entry, and the GOLD installation folder.
- `.g` files use `gold.ico`. GOLD test files use `goldtest.ico` through the `.test` association. Windows resolves compound names such as `.g.test` by their final extension, so other `.test` files may share that icon.
- End users do not need C++ Build Tools, Python, Java, or Node.js.

## Project generator

- `gold new FILE.meta` reads JSON-style metadata and creates a project.
- Supported fields: `name` (required), `version`, `type` (`application` or `library`), `description`, `author`, `license`, `entry`, `directories` (array of relative folders), and `dependencies` (array of package names).
- The generator creates the entry point, declared folders, `README.md`, `.gitignore`, `gold.project`, and a preserved `project.meta` copy. Dependency names are recorded in `packages/dependencies.txt`; they are not downloaded.
- Relative paths are checked to prevent absolute paths and parent-directory traversal. Existing project folders are never overwritten.
- `--dry-run` previews generation without writing. `--del` deletes the source metadata only after successful generation.

## Runtime and language

- `gold run` executes GOLD source using the bundled runtime.
- `gold build` creates a standalone Windows executable by copying the GOLD runtime and embedding validated source.
- `gold Test` discovers `.g.test` files recursively and can also test one file.
- `gpkg add` and `gpkg remove` handle local `.g` and `.dll` files.

## Current limitations

- The bootstrap implementation is C++ and is not self-hosted yet.
- `gold build` packages the interpreter runtime and source together. It is not yet a direct machine-code compiler.
- The language grammar is a small prototype: variables, basic values, arithmetic, comparisons, print, println, assert, if/else, and fun main().
- `gc.collect()` is a placeholder. A real controlled garbage collector is not implemented.
- Remote package registry, dependency resolution, remote updates, and DLL linking/ABI are not implemented.
- Windows x64 only. Cross-platform support is not implemented.
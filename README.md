# GOLD

**Rust may be tough. But GOLD doesn't rust.**

GOLD is an experimental programming language and native Windows toolchain. This repository contains its C++17 bootstrap runtime, graphical installer, uninstaller, project generator, command wrappers, examples, and tests.

> **Current status:** early development prototype, version `0.2.0-dev`. GOLD is not yet a self-hosting compiler and does not compile source directly into machine instructions.

## Quick start

1. Download and run **only `goldsetup.exe`** from the GOLD repository.
2. On a clean system, the installer downloads `gold.exe`, `uninstall.exe`, `gold.ico`, and `goldtest.ico` directly from the public GitHub repository.
3. Choose **On this user only**, **On every user**, or **Custom location**.
4. Choose the file associations and finish the wizard.
5. Open a new Command Prompt and run `gold version`.

The installer is self-contained and does not require the other files to sit beside it. It downloads the runtime, uninstaller, and icons into a temporary folder, then installs them. It creates the `gold.cmd` and `gpkg.cmd` command wrappers itself, registers the selected file associations, and adds the command-wrapper directory to PATH.

If GOLD is already installed, the installer detects whether it is installed for the current user or all users and presents **Update** and **Uninstall**. Update downloads the latest runtime, uninstaller, and icons from GitHub while keeping the existing installation folder and scope. Uninstall launches GOLD's registered uninstaller.

## Project generation with .meta

A `.meta` file is a JSON project blueprint. It can define the project identity, kind, entry point, descriptive metadata, extra folders, and package dependencies.

Example:

```json
{
  "name": "MyGame",
  "version": "1.0.0",
  "type": "application",
  "description": "A sample GOLD game.",
  "author": "Your Name",
  "license": "MIT",
  "entry": "src/main.g",
  "directories": ["assets", "assets/textures", "tests", "docs"],
  "dependencies": ["threez.g", "threez.dll"]
}
```

Generate a project:

```cmd
gold new project.meta
```

Preview the planned project without writing files:

```cmd
gold new project.meta --dry-run
```

Delete the metadata file only after successful generation:

```cmd
gold new project.meta --del
```

The generator validates the project name and relative paths, refuses to overwrite an existing project, creates the entry point, folders, `README.md`, `.gitignore`, `gold.project`, and a copy of `project.meta`. Dependencies are written to `packages/dependencies.txt` as a manifest for future package resolution. The current generator records dependencies; it does not download them yet.

See `project.meta.example` for a complete example.

## Commands

| Command | Purpose |
| --- | --- |
| `gold run FILE.g` | Run a GOLD source file |
| `gold build FILE.g` | Create a standalone Windows executable |
| `gold Test` | Discover and run `.g.test` files recursively |
| `gold Test FILE.g.test` | Run one test file |
| `gold new FILE.meta` | Generate a project |
| `gold new FILE.meta --dry-run` | Preview project generation |
| `gold new FILE.meta --del` | Generate, then delete the metadata file |
| `gold version` | Print the runtime version |
| `gold help` | Show command help |
| `gpkg add LIBRARY` | Add a local `.g` or `.dll` library |
| `gpkg remove LIBRARY` | Remove a local package |
| `gpkg update LIBRARY` | Reserved for future registry support |

## Uninstalling

Use **GOLD Uninstaller** in Windows' installed-applications list, or run `uninstall.exe` from the GOLD installation folder. It removes GOLD's PATH entry, its own file associations and uninstall registration, and the GOLD installation folder. Close and reopen Command Prompt afterward.

## Build from source

Requirements: Windows x64, Visual Studio with the **Desktop development with C++** workload (MSVC and Windows SDK), and PowerShell for icon generation.

Run:

```cmd
buildgold.bat
```

End users do **not** need Visual Studio, Python, Java, or Node.js. Prebuilt executables are included in `bin/`.

## Language prototype

The current parser supports `let` and `var`, strings, numbers, booleans, arithmetic, comparisons, `print`, `println`, `assert`, `if/else`, and `fun main()`.

```gold
fun main() {
    println("Hello from GOLD!")
    assert 2 + 2 == 4
}
```

## Current limitations

- The bootstrap implementation is written in C++ and is not self-hosted.
- `gold build` packages the interpreter runtime and source together. It produces a standalone native Windows PE executable, but is not yet a direct machine-code compiler.
- `gc.collect()` is a placeholder. A real controlled garbage collector is not implemented.
- `gpkg` supports local package copying only. There is no remote registry, dependency resolver, or remote update service.
- DLL loading/linking and a stable native ABI are not implemented.
- Windows x64 only. Cross-platform support is not implemented.
- The grammar and standard library are incomplete and may change.

See [docs/STATUS.md](docs/STATUS.md) for implementation status.

## License

GOLD is released under the MIT License. See [LICENSE](LICENSE).
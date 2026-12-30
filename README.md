# GOLD

**Rust may be tough. But GOLD doesn't rust.**

GOLD is an experimental programming language and native Windows toolchain. This repository contains its C++17 bootstrap runtime, graphical installer, command wrappers, examples, and tests.

> **Current status:** early development prototype, version `0.2.0-dev`. GOLD is not yet a self-hosting compiler and does not compile source directly into machine instructions.

## Quick start

1. Download the repository's `bin/goldsetup.exe` and the two icon files in the same folder.
2. Run `goldsetup.exe`.
3. Choose an installation scope:
   - **On this user only** installs under your Windows user profile.
   - **On every user** installs under Program Files and requests administrator approval.
   - **Custom location** lets you choose a folder for a per-user installation.
4. Choose the file associations and finish the wizard.
5. Open a new Command Prompt.

Try:

```cmd
gold version
gold run path\to\main.g
gold build path\to\main.g
gold Test
gpkg add mylibrary.g
```

The installer places `gold.exe`, `gold.ico`, and `goldtest.ico` together in its `bin` folder, installs the `gold` and `gpkg` command wrappers, and adds the wrapper directory to PATH.

### File icons

- `.g` source files use `gold.ico`.
- GOLD test files use `goldtest.ico`.

Windows associates files by their final extension. Therefore, `.g.test` files are handled through the `.test` association. This is a Windows limitation: the current installer cannot give only `.g.test` files a separate icon without affecting other `.test` files.

## Commands

| Command | Purpose |
| --- | --- |
| `gold run FILE.g` | Run a GOLD source file |
| `gold build FILE.g` | Create a standalone Windows executable |
| `gold Test` | Discover and run `.g.test` files recursively |
| `gold Test FILE.g.test` | Run one test file |
| `gold new FILE.meta` | Create a project from a metadata file |
| `gold new FILE.meta --del` | Create the project, then delete the metadata file |
| `gold version` | Print the runtime version |
| `gold help` | Show command help |
| `gpkg add LIBRARY` | Add a local `.g` or `.dll` library |
| `gpkg remove LIBRARY` | Remove a local package |
| `gpkg update LIBRARY` | Reserved for future registry support |

## Build from source

Requirements:

- Windows x64
- Visual Studio with the **Desktop development with C++** workload (MSVC and Windows SDK)
- PowerShell for generating the icon files

Run:

```cmd
buildgold.bat
```

The script locates Visual Studio using `vswhere`, builds the bootstrap runtime and graphical setup wizard with the static MSVC runtime, then runs the GOLD tests.

End users do **not** need Visual Studio, Python, Java, or Node.js. The prebuilt Windows executables are included in `bin/`.

## Language prototype

The current parser supports a deliberately small subset:

- `let` and `var` declarations
- strings, numbers, booleans, and basic arithmetic
- comparisons
- `print` and `println`
- `assert`
- `if` / `else`
- `fun main()`

Example:

```gold
fun main() {
    println("Hello from GOLD!")
    assert 2 + 2 == 4
}
```

## Current limitations

- The bootstrap implementation is written in C++ and is not self-hosted.
- `gold build` copies the GOLD runtime and embeds validated source in a Windows PE executable. It is standalone, but it is **not** a direct machine-code compiler yet.
- `gc.collect()` is currently a placeholder. A real controlled garbage collector is not implemented.
- `gpkg` currently supports local package copying only. There is no remote registry, dependency resolver, or remote update service.
- DLL loading/linking and a stable native ABI are not implemented.
- Windows x64 only. Cross-platform support is not implemented.
- The grammar and standard library are incomplete and may change.

See [docs/STATUS.md](docs/STATUS.md) for the implementation status.

## License

GOLD is released under the MIT License. See [LICENSE](LICENSE).
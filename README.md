# kfs

A minimal i386 kernel written in C and assembly, booted by GRUB through Multiboot. It prints to the screen by writing directly to VGA text memory.

## Layout

- `arch/i386/` — boot code, linker script, GRUB config
- `src/` — kernel entry and terminal (screens, scrollback, cursor)
- `src/drivers/` — VGA text mode and PS/2 keyboard (polling)
- `src/lib/` — string functions and `printk`
- `include/` — headers

## Dependencies

On Debian/Ubuntu or macOS:

```sh
./install_deps.sh
```

On Debian/Ubuntu, installs `make`, `clang`, `binutils`, `grub-common`, `grub-pc-bin`, `xorriso` and `qemu-system-x86`.

On macOS, requires Homebrew and the Xcode Command Line Tools (for `make` and `clang`), then installs `i686-elf-binutils`, `i686-elf-grub`, `xorriso` and `qemu`. The Makefile picks the `i686-elf-` prefixed tools automatically.

## Build

```sh
make
```

Produces `kfs.iso` at the repo root. Intermediate files go to `build/`.

## Run

```sh
make run
```

Boots the ISO in QEMU (`qemu-system-i386`).

## Keys

The keyboard uses a US QWERTY layout. QEMU sends key positions, so on an AZERTY Mac the key labelled `A` types `q`.

| Keys | Action |
|---|---|
| `Alt+F1` … `Alt+F4` | show screen 1 to 4 |
| `Alt+Left` / `Alt+Right` | previous / next screen |
| `PageUp` / `PageDown` | scroll the history by a page |
| `Shift+Up` / `Shift+Down` | scroll the history by a line |

On a Mac, `Alt` is `Option`; `F1`, `PageUp` and `PageDown` may need `Fn`.

## Clean

```sh
make clean   # remove build/
make fclean  # also remove kfs.iso
make re      # fclean then build
```

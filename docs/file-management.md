# File management

## File selection and `lf`

### Upload and download dialogs

The `FileChooser` portal opens `lf` in a floating `st` window. Other portal
interfaces remain on GTK, and Glide uses the XDG file-picker preference.
The default `inode/directory` application also opens `lf` in `st`.

On OpenRC, bootstrap builds the chooser backend against `libelogind` and
installs a user D-Bus activation entry. This avoids the AUR backend's missing
`libsystemd.so.0` dependency. Systemd installations use the packaged AUR
backend.

### Navigation and previews

`lf` sorts by modification time and shows timestamps. Useful sort keys are:

| Keys | Action |
| --- | --- |
| `s`, then `t` | Sort by modification time |
| `s`, then `b` | Sort by file birth time, where supported |
| `z`, then `r` | Reverse the sort order |

The `lfub` launcher uses Ueberzug++ to show image, PDF first-page, and video
previews as pixel overlays in X11. Chafa is the fallback outside X11, and
text previews use `bat`. Both `file.desktop` and the portal file chooser
launch `lfub`, so they share the same preview path. Filename icons use
single-color Font Awesome solid glyphs.

### File actions

| Key | Action |
| --- | --- |
| `Space` | Select or deselect a file |
| `D` | Delete the current or selected files after confirmation |
| `M` | Mark files to move |
| `C` | Mark files to copy |
| `R` | Rename the current file |
| `p` | Complete a marked move or copy in the destination directory |

Press `Super+R` to open `lf` in a dedicated terminal. Enter opens PDFs in
Zathura, images in nsxiv, audio and video in MPV, and text files in Neovim.
When an application is opened from `lf`, dwm hides the originating terminal
and restores it when the viewer closes. Zathura opened from Neovim or another
application remains a separate window.

Modern Word `.docx` files get a text preview through Docxy's Markdown export.
The preview is cached by file metadata. Run `docxy file.docx` to edit a
document; the default launcher enables Vim mode. The preview contains document
text, not Word's page layout.

## File compression

Run `compress path/to/file` and press Tab for file completion. The command
creates a sibling output such as `photo_compressed.jpg`; it never changes the
source. PNG, JPEG, and PDF are supported.

Without `--size`, compression is lossless. PNG metadata is retained, JPEG
image data and markers are preserved, and qpdf rewrites PDF streams and
objects without downsampling embedded images.

### Set a maximum size

Use `--size` to request a hard maximum output size:

```sh
compress --size 2MB photo.jpg
compress --size 2MiB document.pdf
compress -s 750KB image.png
```

Units are case-insensitive. `KB`/`MB`/`GB` are decimal; `KiB`/`MiB`/`GiB` are
binary. For example, `2Mb` means 2 MB (2,000,000 bytes).

If lossless compression cannot meet the limit, the command tries lossy
encoding and searches for the highest quality it can fit. It creates no
output if it cannot meet the requested size.

- **PNG:** pngquant applies perceptual palette quantization at its slowest
  quality setting and preserves transparency; oxipng then optimizes the file.
- **JPEG:** jpegoptim uses target-size mode and quality controls.
- **PDF:** qpdf first tries image optimization without changing resolution.
  If needed, Ghostscript tests image resolution and JPEG quality settings to
  fit the cap.

Animated PNG is supported in lossless mode, but not with `--size`.

### PDF quality notes

The Ghostscript fallback can change or drop PDF elements that do not appear
on the page, including some annotations and hyperlinks. The original remains
untouched. Review compressed scans at full size before submitting them.

The [pdfx project](https://github.com/SriPrarabdha/pdfx) uses Ghostscript's
standard `/printer`, `/ebook`, and `/screen` presets. This command uses
Ghostscript directly alongside qpdf so it can honor an exact byte limit
without adding a wrapper dependency.

Bootstrap installs `oxipng`, `pngquant`, `jpegoptim`, `qpdf`, and Ghostscript.
For details, see the projects' [pngquant](https://pngquant.org/),
[Oxipng](https://github.com/oxipng/oxipng),
[jpegoptim](https://github.com/tjko/jpegoptim),
[qpdf](https://qpdf.readthedocs.io/en/latest/cli.html), and
[Ghostscript](https://ghostscript.readthedocs.io/en/latest/VectorDevices.html)
documentation.

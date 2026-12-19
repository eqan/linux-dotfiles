# File management

## File selection and `lf`

The portal configuration sends the `FileChooser` interface to the terminal
chooser while leaving other portal interfaces on GTK. The file chooser opens
`lf` inside a floating `st` window, so uploads and downloads stay in the
current X session. Glide enables the XDG file-picker preference. On
OpenRC, bootstrap builds the small chooser backend against `libelogind` and
installs a user D-Bus activation entry, avoiding the AUR binary's unavailable
`libsystemd.so.0` dependency. On systemd, the packaged AUR backend is used.

`lf` opens sorted by most recently modified, with timestamps shown. Useful
sort shortcuts are `s` then `t` for modification time, `s` then
`b` for file birth time where supported, and `z` then `r` to reverse the sort
order. Filename icons use Font Awesome solid glyphs in one muted color. The
`lfub` launcher uses Ueberzug++ to render images, PDF first pages, and video
thumbnails as pixel overlays in X11, avoiding the soft character-art look.
Chafa remains the fallback outside X11, and text previews use `bat`. The
`file.desktop` entry and the portal file chooser both launch `lfub` so they use
the same preview path.

File actions use uppercase shortcuts: `D` deletes the current or selected
files after confirmation, `M` marks them to move, `C` copies them, and `R`
renames the current file. After `M` or `C`, navigate to the destination and
press `p` to complete the move or copy. Use `Space` to select multiple files.

`Super+R` opens LF in a dedicated terminal. Pressing Enter opens PDFs in
Zathura, images in nsxiv, and audio/video in MPV. When started from LF, dwm
detects LF in the viewer process ancestry, hides the originating terminal, and
restores it when the viewer closes. Zathura launched from Neovim or elsewhere
remains a separate window. Text files open in Neovim inside LF.

Modern Word `.docx` files get a text preview through Docxy's Markdown export.
The converted preview is cached by file metadata, so revisiting a document is
fast. Open a document with `docxy file.docx` to edit it; Vim mode is enabled by
the default launcher. The lf preview shows document text, not Word's page layout.

## File compression

Run `compress path/to/file` and press Tab for supported file completion. The
command writes a sibling copy such as `photo_compressed.jpg` and never changes
the source. It supports PNG, JPEG, and PDF. Without a size target, compression
is lossless: PNG metadata is retained, JPEG image data and markers are
preserved, and qpdf rewrites PDF streams and objects without downsampling
embedded images.

Use `--size` to request a hard maximum output size:

```sh
compress --size 2MB photo.jpg
compress --size 2MiB document.pdf
compress -s 750KB image.png
```

The units are case-insensitive. `KB`/`MB`/`GB` are decimal units, while
`KiB`/`MiB`/`GiB` are binary units; for example, `2Mb` is accepted as 2 MB
(2,000,000 bytes). If lossless compression cannot meet the limit, the command
uses format-specific lossy encoding and searches for the highest quality
setting it finds that stays within the cap. It creates no output if it cannot
meet the requested size. PNG uses pngquant's perceptual palette quantization
at its slowest quality setting, preserves transparency, then runs oxipng;
JPEG uses jpegoptim's target-size mode and quality controls; PDF tries qpdf
image optimization first, then uses Ghostscript's PDF writer to downsample
images if qpdf cannot meet the cap. qpdf recompresses images without changing
their resolution; Ghostscript tests image resolution and JPEG quality settings
to fit the requested size. Animated PNG is supported in lossless mode, but not
with `--size`.

The Ghostscript fallback can alter or drop PDF elements that do not appear on
the page, such as some annotations and hyperlinks. The original remains
untouched; review compressed scans at full size before submitting them. The
[pdfx project](https://github.com/SriPrarabdha/pdfx) uses Ghostscript's standard
`/printer`, `/ebook`, and `/screen` presets. This compress command uses the
same Ghostscript engine directly, alongside qpdf, so it can honor an exact byte
limit without adding a wrapper dependency.

The bootstrap installs `oxipng`, `pngquant`, `jpegoptim`, `qpdf`,
and `ghostscript`. The size and quality controls follow the projects'
[pngquant](https://pngquant.org/), [Oxipng](https://github.com/oxipng/oxipng),
[jpegoptim](https://github.com/tjko/jpegoptim),
[qpdf](https://qpdf.readthedocs.io/en/latest/cli.html), and
[Ghostscript](https://ghostscript.readthedocs.io/en/latest/VectorDevices.html)
documentation.

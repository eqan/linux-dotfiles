# mdslides quick reference

`mdslides` converts Markdown into one-slide-per-page PDFs. Its default is a
16:9 page, the existing navy/blue/teal/gold pitch palette, and automatic slide
splitting. The input's sibling `.pdf` is the default output.

## Common commands

```sh
# Render and open a presentation
mdslides notes.md --open

# Split a report at each level-two heading
mdslides report.md --split h2 --theme pitch

# Add the bundled portrait to the cover
mdslides deck.md --profile-image

# Use a local portrait and custom brand colors
mdslides deck.md --profile-image ./portrait.png \
  --primary-color '#2468a0' --accent-color '#d4a33f'

# Render a plain document without the portrait or slide numbers
mdslides notes.md --no-profile-image --no-page-numbers

# Create a named output and use a 4:3 page
mdslides notes.md --page-size 4:3 -o /tmp/notes-presentation.pdf

# Render Mermaid source as text, even without Mermaid CLI installed
mdslides architecture.md --mermaid code
```

Run `mdslides --help` for concise option help or `man mdslides` for the full
manual. The feature showcase source and compiled PDF are under
`~/.local/share/doc/mdslides/examples/`.

## Slide splitting

- `auto` uses explicit `---` separators first, then headings, then groups of
  Markdown blocks for unstructured notes.
- `separator` starts a slide at each line containing only `---`. Separators
  inside fenced code are ignored.
- `h1`, `h2`, or `h3` starts a new slide at each heading of that level.
- `blocks` groups blank-line-separated blocks; set the group size with
  `--blocks-per-slide`.
- `none` keeps the full document on one slide.

For predictable output, add YAML front matter:

```yaml
---
title: Quarterly plan
subtitle: From goals to delivery
author: Eqan Ahmad
theme: pitch
page_size: "16:9"
split: h2
footer: Internal planning
profile_image: auto
primary_color: '#2f6fed'
---
```

Available themes are `pitch`, `forest`, `violet`, and `paper`. CLI options
override front matter. A front-matter author automatically enables the bundled
portrait if it is available; use `--no-profile-image` to turn that off. Plain
Markdown without an author stays unbranded unless `--profile-image` is passed.

## Supported content and rendering

Headings, paragraphs, emphasis, links, images, lists, blockquotes, tables,
inline code, and fenced code blocks are rendered from Markdown. Relative image
paths resolve from the Markdown file's directory. Mermaid blocks render as
images by default; this requires `mmdc`, or `bun`/`npx` to invoke Mermaid CLI.
Use `--mermaid code` to print Mermaid source as a code block instead.

Text that exceeds the slide's available height is scaled to fit. For long
reports, split at headings or separators to keep the text readable.

## Dependencies and troubleshooting

- PDF output needs Python 3 and Chromium, Google Chrome, or Microsoft Edge.
- Markdown parsing uses `lowdown` when installed. Otherwise install
  `markdown-it-py` with `python -m pip install markdown-it-py`.
- Mermaid image rendering needs Mermaid CLI. If it is unavailable, install
  `mmdc` or use `--mermaid code`.
- On Linux, `--open` launches Zathura when available, then falls back to
  `xdg-open`.
- The shell launcher runs the standalone renderer at
  `~/.local/share/mdslides/render.py` with system Python 3.
- Outputs are written beside each input by default. Use `-o` to choose a
  different PDF path for one input.

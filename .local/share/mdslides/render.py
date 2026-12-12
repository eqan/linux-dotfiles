#!/usr/bin/env python3
"""Render Markdown documents as polished slide-per-page PDFs.

Examples:
  mdslides notes.md
  mdslides notes.md --split h2 --theme pitch --profile-image
  mdslides notes.md --primary-color '#275dad' --page-size 16:9 --no-profile-image
"""
from __future__ import annotations

import argparse
import html
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

try:
    import yaml
except ImportError:
    yaml = None

REPO_ROOT = Path(__file__).resolve().parent
PORTRAIT_PNG = REPO_ROOT / "profile.png"
PORTRAIT_JPG = REPO_ROOT / "profile.jpg"

THEMES: dict[str, dict[str, str]] = {
    "pitch": {
        "primary": "#2f6fed", "secondary": "#43b89c", "accent": "#d8a84e",
        "ink": "#10233f", "background": "#eef3f8", "surface": "#fbfcfe",
        "surface_alt": "#f3f7fb", "muted": "#8090a5", "border": "#dbe5ef",
        "cover": "#10233f", "cover_text": "#f7fbff", "cover_muted": "#d6e4f2",
        "table_head": "#183858",
    },
    "forest": {
        "primary": "#18765c", "secondary": "#b68b31", "accent": "#6b59a5",
        "ink": "#17342c", "background": "#edf4ef", "surface": "#fbfdfb",
        "surface_alt": "#f1f7f2", "muted": "#71867b", "border": "#d9e7dc",
        "cover": "#17342c", "cover_text": "#f6fcf7", "cover_muted": "#d7e9dc",
        "table_head": "#214d3e",
    },
    "violet": {
        "primary": "#6b4db4", "secondary": "#2d8b91", "accent": "#d28a42",
        "ink": "#28213b", "background": "#f2eff8", "surface": "#fcfbfe",
        "surface_alt": "#f5f2fa", "muted": "#817995", "border": "#e1dced",
        "cover": "#28213b", "cover_text": "#faf8ff", "cover_muted": "#e0dcef",
        "table_head": "#3f315d",
    },
    "paper": {
        "primary": "#235b91", "secondary": "#4f7864", "accent": "#bd7a34",
        "ink": "#1d2935", "background": "#f2f0eb", "surface": "#fffefa",
        "surface_alt": "#f7f4ed", "muted": "#7b7d7e", "border": "#e3dfd4",
        "cover": "#233243", "cover_text": "#fffefa", "cover_muted": "#e2e8ed",
        "table_head": "#304b64",
    },
}

PAGE_SIZES = {
    "16:9": ("13.333333in 7.5in", "13.333333in", "7.5in"),
    "4:3": ("10in 7.5in", "10in", "7.5in"),
    "a4": ("297mm 210mm", "297mm", "210mm"),
    "letter": ("11in 8.5in", "11in", "8.5in"),
}

CSS = """
@page { size: __PAGE__; margin: 0; }
* { box-sizing: border-box; }
html, body {
  margin: 0; padding: 0; color: __INK__; background: __BACKGROUND__;
  font-family: __FONT__; font-size: __FONTSIZE__px; line-height: 1.42;
  -webkit-print-color-adjust: exact; print-color-adjust: exact;
}
body { counter-reset: slide; }
section.slide {
  counter-increment: slide; position: relative; width: __WIDTH__; height: __HEIGHT__;
  overflow: hidden; padding: .62in .74in .56in; page-break-after: always;
  break-after: page; background: __SURFACE__;
}
section.slide:last-child { page-break-after: auto; break-after: auto; }
section.slide::before {
  content: ""; position: absolute; inset: 0 0 auto 0; height: 5px;
  background: linear-gradient(90deg, __PRIMARY__ 0 42%, __SECONDARY__ 42% 70%, __ACCENT__ 70%);
}
section.slide::after {
  content: counter(slide, decimal-leading-zero); position: absolute; right: .74in;
  bottom: .28in; color: __MUTED__; font-size: 9px; font-weight: 700; letter-spacing: .16em;
}
section.slide:nth-child(even) { background: __SURFACE_ALT__; }
section.slide.cover {
  display: flex; flex-direction: column; justify-content: center;
  background: __COVER__; color: __COVER_TEXT__;
}
section.slide.cover::before {
  height: 8px; background: linear-gradient(90deg, __PRIMARY__, __SECONDARY__, __ACCENT__);
}
section.slide.cover::after { color: #a9bed8; }
body.no-page-numbers section.slide::after { content: none; }
.slide-content { position: relative; z-index: 1; width: 100%; }
h1 {
  color: __INK__; font-size: 29px; line-height: 1.08; letter-spacing: -.025em;
  margin: 0 0 12px; max-width: 11in; break-after: avoid;
}
h2 {
  color: __PRIMARY__; font-size: 12px; line-height: 1.2; letter-spacing: .13em;
  text-transform: uppercase; margin: 0 0 12px; break-after: avoid;
}
h3 { color: __INK__; font-size: 18px; margin: 14px 0 7px; break-after: avoid; }
section.slide:not(.cover) .slide-content > h2:first-child {
  color: __INK__; font-size: 29px; letter-spacing: -.025em; line-height: 1.08;
  text-transform: none;
}
section.slide.cover h1 { color: __COVER_TEXT__; font-size: 35px; max-width: 9.5in; }
section.slide.cover h2 { color: #71d3ba; }
p { margin: 0 0 10px; max-width: 11.3in; }
section.slide.cover p { color: __COVER_MUTED__; font-size: 16px; max-width: 9in; }
section.slide.cover p.cover-author {
  color: __COVER_TEXT__; font-size: 17px; font-weight: 650;
  letter-spacing: .01em; margin: 5px 0 14px;
}
ul, ol { margin: 5px 0 12px; padding-left: 1.35em; }
li { margin: 3px 0; padding-left: .1em; }
blockquote {
  margin: 10px 0 14px; padding: 8px 14px; border-left: 3px solid __PRIMARY__;
  background: __SURFACE_ALT__;
}
blockquote p:last-child { margin-bottom: 0; }
hr { border: 0; border-top: 1px solid __BORDER__; margin: 12px 0; }
pre {
  margin: 8px 0 12px; padding: 12px 14px; overflow: hidden; color: #e8eef6;
  background: #172537; border-radius: 7px; font-size: .78em; line-height: 1.35;
  white-space: pre-wrap; overflow-wrap: anywhere;
}
code {
  color: #183858; background: #e9f0f7; border-radius: 4px; padding: 1px 4px;
  font-family: "JetBrains Mono", "Cascadia Code", Consolas, monospace; font-size: .9em;
}
pre code { color: inherit; background: transparent; padding: 0; }
a { color: __PRIMARY__; text-decoration: underline; text-underline-offset: 2px; }
section.slide.cover a { color: #9ee8d1; }
strong { color: __INK__; }
section.slide.cover strong { color: #9ee8d1; }
table {
  width: 100%; border-collapse: separate; border-spacing: 0; margin: 7px 0 10px;
  break-inside: avoid; font-size: .82em; background: rgba(255,255,255,.78);
}
th, td { border-bottom: 1px solid __BORDER__; padding: 6px 9px; text-align: left; vertical-align: top; }
th { color: #fff; background: __TABLE_HEAD__; font-size: .88em; letter-spacing: .07em; text-transform: uppercase; }
tr:last-child td { border-bottom: 0; }
img { max-width: 100%; }
.slide-content img:not(.cover-credit) {
  display: block; max-height: 3.8in; width: auto; height: auto; margin: 8px auto;
  object-fit: contain;
}
figure.diagram { margin: 3px auto 8px; break-inside: avoid; text-align: center; }
figure.diagram img { max-width: 96%; max-height: 4.2in; border: 0; border-radius: 0; box-shadow: none; }
section.slide.cover .cover-credit {
  position: absolute; z-index: 0; right: .35in; bottom: .08in;
  height: 2.8in; width: auto; max-width: 3.1in; object-fit: contain; object-position: right bottom;
}
.slide-footer {
  position: absolute; left: .74in; bottom: .28in; z-index: 2;
  max-width: 78%; color: __MUTED__; font-size: 9px;
}
section.slide.cover .slide-footer { color: #a9bed8; }
body.no-page-numbers .slide-footer { left: .74in; }
"""


def find_chromium() -> Path:
    candidates = (
        Path("/Applications/Chromium.app/Contents/MacOS/Chromium"),
        Path("/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"),
        Path("/opt/homebrew/bin/chromium"),
        Path("/usr/bin/chromium"),
        Path("/usr/bin/google-chrome"),
        Path.home() / "AppData" / "Local" / "Google" / "Chrome" / "Application" / "chrome.exe",
        Path(os.environ.get("PROGRAMFILES", "C:/Program Files")) / "Google" / "Chrome" / "Application" / "chrome.exe",
        Path(os.environ.get("PROGRAMFILES", "C:/Program Files")) / "Microsoft" / "Edge" / "Application" / "msedge.exe",
    )
    for path in candidates:
        if path.is_file():
            return path
    for name in ("chromium", "google-chrome", "google-chrome-stable", "chrome", "msedge"):
        found = shutil.which(name)
        if found:
            return Path(found)
    raise SystemExit("Chromium, Google Chrome, or Microsoft Edge is required to print the PDF.")


def split_front_matter(markdown: str) -> tuple[str, str]:
    lines = markdown.splitlines()
    if not lines or lines[0].strip() != "---":
        return "", markdown
    for index in range(1, len(lines)):
        if lines[index].strip() in {"---", "..."}:
            return "\n".join(lines[1:index]), "\n".join(lines[index + 1 :]) + "\n"
    return "", markdown


def parse_metadata(front: str) -> dict[str, Any]:
    metadata: dict[str, Any] = {}
    if yaml is not None:
        try:
            value = yaml.safe_load(front)
            if isinstance(value, dict):
                metadata.update(value)
        except Exception:
            pass
    for line in front.splitlines():
        match = re.match(r"^\s*(?:#{1,6}\s*)?([A-Za-z][\w-]*):\s*(.*?)\s*$", line)
        if not match:
            continue
        key = match.group(1).lower().replace("-", "_")
        raw = match.group(2).strip()
        if len(raw) > 1 and raw[0] == raw[-1] and raw[0] in {"'", '"'}:
            raw = raw[1:-1]
        elif raw[:1] in {"'", '"'}:
            raw = raw[1:]
        if key == "page_size" and re.fullmatch(r"\d+:\d+", raw):
            # YAML 1.1 readers may parse an unquoted 16:9 as a sexagesimal
            # integer. Preserve aspect ratios as strings for front matter.
            metadata[key] = raw
        else:
            metadata.setdefault(key, raw)
    return {str(key).lower().replace("-", "_"): value for key, value in metadata.items()}


def prepare_markdown(markdown: str) -> tuple[dict[str, Any], str]:
    front, body = split_front_matter(markdown)
    metadata = parse_metadata(front)
    body = re.sub(
        r"<!-- CLEAN_DECK_REMOVE_START -->.*?<!-- CLEAN_DECK_REMOVE_END -->\n{0,2}",
        "",
        body,
        flags=re.S,
    )
    return metadata, body.strip() + "\n"


def outside_fence_headings(markdown: str) -> list[tuple[int, int]]:
    found: list[tuple[int, int]] = []
    fence: str | None = None
    for index, line in enumerate(markdown.splitlines()):
        stripped = line.lstrip()
        if fence:
            if stripped.startswith(fence):
                fence = None
            continue
        if stripped.startswith(chr(96) * 3) or stripped.startswith("~~~"):
            fence = stripped[:3]
            continue
        match = re.match(r"^(#{1,6})\s+", stripped)
        if match:
            found.append((index, len(match.group(1))))
    return found


def split_separator(markdown: str) -> list[str]:
    slides: list[str] = []
    current: list[str] = []
    fence: str | None = None
    for line in markdown.splitlines():
        stripped = line.lstrip()
        if fence:
            current.append(line)
            if stripped.startswith(fence):
                fence = None
        elif stripped.startswith(chr(96) * 3) or stripped.startswith("~~~"):
            fence = stripped[:3]
            current.append(line)
        elif re.fullmatch(r"\s*---\s*", line):
            if "\n".join(current).strip():
                slides.append("\n".join(current).strip())
            current = []
        else:
            current.append(line)
    if "\n".join(current).strip():
        slides.append("\n".join(current).strip())
    return slides or [markdown.strip()]


def split_heading(markdown: str, level: int) -> list[str]:
    starts = {line for line, found_level in outside_fence_headings(markdown) if found_level == level}
    slides: list[str] = []
    current: list[str] = []
    for index, line in enumerate(markdown.splitlines()):
        if index in starts and current and "\n".join(current).strip():
            slides.append("\n".join(current).strip())
            current = []
        current.append(line)
    if "\n".join(current).strip():
        slides.append("\n".join(current).strip())
    return slides or [markdown.strip()]


def split_blocks(markdown: str, per_slide: int) -> list[str]:
    blocks: list[str] = []
    current: list[str] = []
    fence: str | None = None
    for line in markdown.splitlines():
        stripped = line.lstrip()
        if fence:
            current.append(line)
            if stripped.startswith(fence):
                fence = None
        elif stripped.startswith(chr(96) * 3) or stripped.startswith("~~~"):
            fence = stripped[:3]
            current.append(line)
        elif not stripped:
            if current:
                blocks.append("\n".join(current))
                current = []
        else:
            current.append(line)
    if current:
        blocks.append("\n".join(current))
    return [
        "\n\n".join(blocks[index : index + per_slide])
        for index in range(0, len(blocks), per_slide)
    ] or [markdown.strip()]


def split_slides(markdown: str, mode: str, per_slide: int) -> list[str]:
    headings = outside_fence_headings(markdown)
    if mode == "auto":
        if len(split_separator(markdown)) > 1:
            mode = "separator"
        elif any(level == 1 for _, level in headings) and any(level == 2 for _, level in headings):
            mode = "h2"
        elif sum(level == 1 for _, level in headings) > 1:
            mode = "h1"
        elif sum(level == 2 for _, level in headings) > 1:
            mode = "h2"
        elif sum(level == 3 for _, level in headings) > 1:
            mode = "h3"
        else:
            result = split_blocks(markdown, per_slide)
            return result if len(result) > 1 else [markdown.strip()]
    if mode == "separator":
        return split_separator(markdown)
    if mode in {"h1", "h2", "h3"}:
        return split_heading(markdown, int(mode[1]))
    if mode == "blocks":
        return split_blocks(markdown, per_slide)
    return [markdown.strip()]


def first_heading(markdown: str) -> str:
    lines = markdown.splitlines()
    for index, _ in outside_fence_headings(markdown):
        match = re.match(r"^#{1,6}\s+(.+?)\s*#*\s*$", lines[index].lstrip())
        if match:
            return match.group(1).strip()
    return ""


def markdown_to_html(markdown: str) -> str:
    lowdown = shutil.which("lowdown")
    if lowdown:
        result = subprocess.run(
            [lowdown, "-Thtml"], input=markdown, text=True, capture_output=True
        )
        if result.returncode:
            raise SystemExit(result.stderr.strip() or "lowdown could not convert the Markdown.")
        rendered = result.stdout
    else:
        try:
            from markdown_it import MarkdownIt
        except ImportError as exc:
            raise SystemExit(
                "Install lowdown or run: python -m pip install markdown-it-py"
            ) from exc
        rendered = MarkdownIt("default", {"html": True}).render(markdown)
    body = re.search(r"<body(?:\s[^>]*)?>(.*?)</body\s*>", rendered, flags=re.I | re.S)
    return body.group(1) if body else rendered


def mermaid_pattern() -> re.Pattern[str]:
    fence = re.escape(chr(96) * 3)
    return re.compile(r"(?ms)^" + fence + r"[ \t]*mermaid[^\n]*\n(.*?)^" + fence + r"[ \t]*$", re.I)


def sanitize_mermaid(src: str, palette: dict[str, str], font_family: str) -> str:
    variables = {
        "fontFamily": font_family,
        "fontSize": "16px",
        "primaryColor": blend(palette["primary"], "#ffffff", .88),
        "primaryTextColor": palette["ink"],
        "primaryBorderColor": palette["primary"],
        "lineColor": blend(palette["ink"], palette["background"], .35),
        "secondaryColor": blend(palette["secondary"], "#ffffff", .88),
        "secondaryTextColor": palette["ink"],
        "secondaryBorderColor": palette["secondary"],
        "tertiaryColor": blend(palette["accent"], "#ffffff", .88),
        "tertiaryTextColor": palette["ink"],
        "tertiaryBorderColor": palette["accent"],
        "clusterBkg": palette["surface"],
        "clusterBorder": palette["border"],
    }
    config = {
        "theme": "base",
        "themeVariables": variables,
        "flowchart": {"htmlLabels": False, "curve": "basis", "nodeSpacing": 32, "rankSpacing": 38},
    }
    init = "%%{init: " + json.dumps(config, separators=(",", ":")) + "}%%"
    output: list[str] = []
    for line in src.splitlines():
        stripped = line.strip()
        if stripped.startswith("%%") or re.search(r"@\{[^}]*animation[^}]*\}", stripped):
            continue
        output.append(re.sub(r"\s+\w+@(-->|---|-\.->|==>)", r" \1", line))
    return init + "\n" + "\n".join(output).strip() + "\n"


def find_mmdc() -> list[str]:
    found = shutil.which("mmdc")
    if found:
        return [found]
    cache = Path.home() / ".npm" / "_npx"
    if cache.is_dir():
        matches = sorted(cache.glob("*/node_modules/.bin/mmdc"))
        if matches:
            return [str(matches[-1])]
    bun = shutil.which("bun")
    if bun:
        return [bun, "x", "--bun", "@mermaid-js/mermaid-cli@11"]
    npx = shutil.which("npx") or shutil.which("npx.cmd")
    if npx:
        return [npx, "--yes", "@mermaid-js/mermaid-cli@11"]
    raise SystemExit("Mermaid needs mmdc, bun, or npx. Use --mermaid code to show its source.")


def render_mermaid(blocks: list[str], build: Path, puppeteer: Path,
                   palette: dict[str, str], font_family: str, scale: int) -> list[Path]:
    if not blocks:
        return []
    source = build / "diagrams.md"
    fence = chr(96) * 3
    source.write_text(
        "\n".join(fence + "mermaid\n" + sanitize_mermaid(item, palette, font_family).strip() + "\n" + fence for item in blocks),
        encoding="utf-8",
    )
    output = build / "diagrams-out.md"
    subprocess.run(
        [*find_mmdc(), "-i", str(source), "-o", str(output), "-e", "png",
         "-b", "transparent", "-s", str(scale), "--puppeteerConfigFile", str(puppeteer)],
        check=True, cwd=build,
    )
    def number(path: Path) -> int:
        match = re.search(r"(\d+)$", path.stem)
        return int(match.group(1)) if match else 0
    images = sorted(build.glob("diagrams-out*.png"), key=number)
    if len(images) != len(blocks):
        raise SystemExit(f"Mermaid rendered {len(images)} images for {len(blocks)} diagrams.")
    return images


def normalize_color(value: str, label: str) -> str:
    value = str(value).strip()
    if re.fullmatch(r"#[0-9a-fA-F]{3}", value):
        value = "#" + "".join(character * 2 for character in value[1:])
    if not re.fullmatch(r"#[0-9a-fA-F]{6}", value):
        raise SystemExit(f"{label} must be a hex color such as #2f6fed.")
    return value.lower()


def blend(color: str, other: str, ratio: float) -> str:
    def channels(value: str) -> tuple[int, int, int]:
        value = normalize_color(value, "color")[1:]
        return tuple(int(value[index:index + 2], 16) for index in (0, 2, 4))
    first, second = channels(color), channels(other)
    values = tuple(round(a * (1 - ratio) + b * ratio) for a, b in zip(first, second))
    return "#" + "".join(f"{value:02x}" for value in values)


def make_palette(theme: str, overrides: dict[str, str | None]) -> dict[str, str]:
    if theme not in THEMES:
        raise SystemExit(f"Unknown theme {theme!r}. Choose: {', '.join(THEMES)}.")
    palette = dict(THEMES[theme])
    for key, value in overrides.items():
        if value is not None:
            palette[key] = normalize_color(value, key.replace("_", " "))
    palette["table_head"] = blend(palette["ink"], palette["primary"], .24)
    return palette


def render_css(palette: dict[str, str], page_size: str, font_family: str,
               font_size: float) -> str:
    if not re.fullmatch(r"[A-Za-z0-9 ,_'\"-]{1,120}", font_family.strip()):
        raise SystemExit("Font family contains unsupported CSS characters.")
    page, width, height = PAGE_SIZES[page_size.lower()]
    replacements = {
        "__PAGE__": page, "__WIDTH__": width, "__HEIGHT__": height,
        "__FONT__": font_family, "__FONTSIZE__": str(font_size),
    }
    css = CSS
    for key, value in palette.items():
        css = css.replace("__" + key.upper() + "__", value)
    for key, value in replacements.items():
        css = css.replace(key, value)
    return css


def add_cover_details(markdown: str, title: str, subtitle: str,
                      force_subtitle: bool) -> str:
    lines = markdown.splitlines()
    title_lines = [index for index, level in outside_fence_headings(markdown) if level == 1]
    title_index = title_lines[0] if title_lines else None
    if title:
        if title_index is None:
            lines.insert(0, "# " + title)
            title_index = 0
        else:
            lines[title_index] = "# " + title
    if subtitle and subtitle.casefold() not in "\n".join(lines).casefold():
        following = ""
        if title_index is not None:
            following = next(
                (line.strip() for line in lines[title_index + 1:] if line.strip()), ""
            )
        has_intro = bool(
            following and not following.startswith(("#", "-", "*", ">", "|", chr(96)))
            and not re.match(r"^\d+[.)]\s", following)
        )
        if force_subtitle or not has_intro:
            index = title_index + 1 if title_index is not None else 0
            lines[index:index] = ["", subtitle]
    return "\n".join(lines)


def add_author(rendered: str, author: str) -> str:
    if not author or author.casefold() in rendered.casefold():
        return rendered
    extra = '<p class="cover-author">' + html.escape(author) + "</p>"
    match = re.search(r"</p\s*>", rendered, flags=re.I)
    if match:
        return rendered[:match.end()] + extra + rendered[match.end():]
    match = re.search(r"</h1\s*>", rendered, flags=re.I)
    if match:
        return rendered[:match.end()] + extra + rendered[match.end():]
    return extra + rendered


def profile_path(requested: str | None, metadata: dict[str, Any],
                 source: Path, disabled: bool) -> Path | None:
    if disabled:
        return None
    value = requested
    if value is None:
        configured = metadata.get("profile_image")
        value = str(configured) if configured else ("auto" if metadata.get("author") else "none")
    if value.lower() in {"none", "false", "off"}:
        return None
    if value.lower() == "auto":
        for candidate in (PORTRAIT_PNG, PORTRAIT_JPG):
            if candidate.is_file():
                return candidate
        return None
    candidate = Path(value).expanduser()
    if not candidate.is_absolute():
        source_relative = source.parent / candidate
        candidate = source_relative if source_relative.is_file() else candidate.resolve()
    if not candidate.is_file():
        raise SystemExit(f"Profile image not found: {candidate}")
    return candidate.resolve()


def create_slide(markdown: str, index: int, title: str, subtitle: str,
                 author: str, profile_uri: str, footer: str, diagrams: list[Path],
                 diagram_index: list[int], render_diagrams: bool,
                 force_subtitle: bool) -> str:
    is_cover = index == 0 and (bool(title) or any(level == 1 for _, level in outside_fence_headings(markdown)))
    if is_cover:
        markdown = add_cover_details(markdown, title, subtitle, force_subtitle)
    pattern = mermaid_pattern()
    if render_diagrams:
        def replace_diagram(match: re.Match[str]) -> str:
            if diagram_index[0] >= len(diagrams):
                raise SystemExit("The rendered Mermaid image count did not match the Markdown.")
            uri = diagrams[diagram_index[0]].resolve().as_uri()
            diagram_index[0] += 1
            return '\n![Mermaid diagram](' + html.escape(uri, quote=True) + ')\n'
        markdown = pattern.sub(replace_diagram, markdown)
    rendered = markdown_to_html(markdown)
    if is_cover:
        rendered = add_author(rendered, author)
    image = ""
    if is_cover and profile_uri:
        image = '<img class="cover-credit" src="' + html.escape(profile_uri, quote=True) + '" alt="' + html.escape(author or "Profile image", quote=True) + '">'
    footer_html = '<div class="slide-footer">' + html.escape(footer) + "</div>" if footer else ""
    return (
        '<section class="slide' + (" cover" if is_cover else "") + '">'
        '<div class="slide-content">' + rendered + "</div>" + image + footer_html + "</section>"
    )


def render(source: Path, output: Path, options: argparse.Namespace) -> None:
    chromium = find_chromium()
    try:
        raw = source.read_text(encoding="utf-8")
    except OSError as exc:
        raise SystemExit(f"Could not read Markdown: {exc}") from exc
    metadata, markdown = prepare_markdown(raw)
    if not markdown.strip():
        raise SystemExit(f"Markdown has no presentation content: {source}")

    theme = str(options.theme or metadata.get("theme") or "pitch").lower()
    palette = make_palette(theme, {
        "primary": options.primary_color or metadata.get("primary_color"),
        "secondary": options.secondary_color or metadata.get("secondary_color"),
        "accent": options.accent_color or metadata.get("accent_color"),
        "background": options.background_color or metadata.get("background_color"),
        "ink": options.text_color or metadata.get("text_color"),
    })
    inferred_title = first_heading(markdown) or source.stem.replace("_", " ").replace("-", " ").strip()
    title = options.title if options.title is not None else str(metadata.get("title") or inferred_title)
    subtitle = options.subtitle if options.subtitle is not None else str(metadata.get("subtitle") or "")
    author = "" if options.no_author else (
        options.author if options.author is not None else str(metadata.get("author") or "")
    )
    footer = options.footer if options.footer is not None else str(metadata.get("footer") or "")
    page_size = str(options.page_size or metadata.get("page_size") or "16:9").lower()
    if page_size not in PAGE_SIZES:
        raise SystemExit("Choose page size 16:9, 4:3, A4, or letter.")
    split_mode = str(options.split or metadata.get("split") or "auto").lower()
    if split_mode not in {"auto", "separator", "h1", "h2", "h3", "blocks", "none"}:
        raise SystemExit("Choose split mode auto, separator, h1, h2, h3, blocks, or none.")
    slides = split_slides(markdown, split_mode, options.blocks_per_slide)
    profile = profile_path(options.profile_image, metadata, source, options.no_profile_image)
    profile_uri = profile.as_uri() if profile else ""
    mermaid = mermaid_pattern()
    blocks = [match.group(1) for match in mermaid.finditer(markdown)] if options.mermaid == "render" else []

    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="mdslides-") as temp:
        build = Path(temp)
        browser_config = build / "puppeteer.json"
        browser_config.write_text(json.dumps({
            "executablePath": str(chromium),
            "args": ["--no-sandbox", "--disable-gpu"],
        }), encoding="utf-8")
        diagrams = render_mermaid(
            blocks, build, browser_config, palette, options.font_family, options.diagram_scale
        )
        position = [0]
        sections = [
            create_slide(
                slide, index, title, subtitle, author, profile_uri, footer, diagrams,
                position, options.mermaid == "render", options.subtitle is not None,
            )
            for index, slide in enumerate(slides)
        ]
        if position[0] != len(diagrams):
            raise SystemExit("A Mermaid diagram could not be placed into a slide.")
        document_title = html.escape(title or source.stem)
        base = html.escape(source.parent.resolve().as_uri() + "/", quote=True)
        css = render_css(palette, page_size, options.font_family, options.font_size)
        body_class = "no-page-numbers" if options.no_page_numbers else ""
        page = build / "presentation.html"
        page.write_text(
            "<!doctype html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width, initial-scale=1'>"
            f"<base href='{base}'><title>{document_title}</title><style>{css}</style></head>"
            f"<body class='{body_class}'>{''.join(sections)}"
            "<script>window.addEventListener('load',function(){"
            "document.querySelectorAll('.slide').forEach(function(slide){"
            "var content=slide.querySelector('.slide-content');"
            "var style=window.getComputedStyle(slide);"
            "var available=slide.clientHeight-parseFloat(style.paddingTop)-parseFloat(style.paddingBottom);"
            "var needed=content.scrollHeight;"
            "if(needed>available&&needed>0){var scale=available/needed;"
            "content.style.transformOrigin='top left';"
            "content.style.transform='scale('+scale+')';"
            "content.style.width=(100/scale)+'%';}});},{once:true});</script>"
            "</body></html>",
            encoding="utf-8",
        )
        fd, temporary_name = tempfile.mkstemp(prefix="." + output.stem + ".", suffix=".pdf", dir=output.parent)
        os.close(fd)
        temporary_pdf = Path(temporary_name)
        try:
            temporary_pdf.unlink()
            subprocess.run(
                [str(chromium), "--headless=new", "--disable-gpu", "--no-pdf-header-footer",
                 f"--print-to-pdf={temporary_pdf}", page.resolve().as_uri()],
                check=True,
            )
            os.replace(temporary_pdf, output)
        finally:
            temporary_pdf.unlink(missing_ok=True)


def open_pdf(path: Path) -> None:
    if sys.platform == "win32":
        os.startfile(path)  # type: ignore[attr-defined]
        return
    opener = shutil.which("zathura") or shutil.which("xdg-open")
    if sys.platform == "darwin":
        opener = opener or shutil.which("open")
    if not opener:
        raise SystemExit("PDF created, but no PDF viewer launcher was found.")
    subprocess.Popen([opener, str(path)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                     start_new_session=True)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="mdslides",
        description="Convert Markdown into polished slide-per-page PDFs.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
    )
    parser.add_argument("markdown", nargs="+", type=Path, help="Markdown file(s)")
    parser.add_argument("-o", "--output", type=Path, help="PDF output (only with one input)")
    parser.add_argument("--theme", choices=sorted(THEMES), help="Color theme; pitch matches the existing deck")
    parser.add_argument("--primary-color", help="Primary hex color")
    parser.add_argument("--secondary-color", help="Secondary hex color")
    parser.add_argument("--accent-color", help="Accent hex color")
    parser.add_argument("--background-color", help="Slide background hex color")
    parser.add_argument("--text-color", help="Main text hex color")
    parser.add_argument("--profile-image", nargs="?", const="auto", help="Image path; no value selects your portrait")
    parser.add_argument("--no-profile-image", action="store_true", help="Omit the cover portrait")
    parser.add_argument("--title", help="Visible cover title")
    parser.add_argument("--subtitle", help="Cover subtitle")
    parser.add_argument("--author", help="Cover author")
    parser.add_argument("--no-author", action="store_true", help="Omit cover author")
    parser.add_argument("--footer", help="Short footer printed on each slide")
    parser.add_argument("--page-size", choices=("16:9", "4:3", "A4", "letter"), help="Slide aspect ratio")
    parser.add_argument("--split", choices=("auto", "separator", "h1", "h2", "h3", "blocks", "none"), help="Markdown-to-slide rule")
    parser.add_argument("--blocks-per-slide", type=int, default=3, help="Block count for block splitting")
    parser.add_argument("--font-family", default='Inter, "Segoe UI", Arial, sans-serif', help="CSS font-family stack")
    parser.add_argument("--font-size", type=float, default=15, help="Body font size in CSS pixels")
    parser.add_argument("--diagram-scale", type=int, choices=(1, 2, 3), default=2, help="Mermaid image resolution")
    parser.add_argument("--mermaid", choices=("render", "code"), default="render", help="Render Mermaid or show its source")
    parser.add_argument("--no-page-numbers", action="store_true", help="Hide slide numbering")
    parser.add_argument("--open", action="store_true", help="Open the finished PDF")
    return parser


def main() -> int:
    parser = build_parser()
    options = parser.parse_args()
    if options.blocks_per_slide < 1:
        parser.error("--blocks-per-slide must be at least 1")
    if not 8 <= options.font_size <= 36:
        parser.error("--font-size must be between 8 and 36")
    if options.output and len(options.markdown) != 1:
        parser.error("--output requires exactly one input file")
    if len(options.markdown) > 1 and options.open:
        parser.error("--open supports one input file at a time")
    inputs = [path.expanduser().resolve() for path in options.markdown]
    for source in inputs:
        if not source.is_file():
            parser.error(f"Markdown file not found: {source}")
    if options.no_author:
        options.author = ""
    for source in inputs:
        output = options.output.expanduser().resolve() if options.output else source.with_suffix(".pdf")
        render(source, output, options)
        print(f"Wrote {output}")
        if options.open:
            open_pdf(output)
    return 0


if __name__ == "__main__":
    sys.exit(main())

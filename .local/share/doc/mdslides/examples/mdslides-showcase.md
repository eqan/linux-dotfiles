---
title: "mdslides: Markdown to Presentation"
subtitle: "A practical showcase and rendering stress test"
author: "Eqan Ahmad"
theme: pitch
page_size: "16:9"
split: h2
footer: "mdslides feature showcase"
profile_image: "../../../mdslides/profile.png"
primary_color: "#2f6fed"
secondary_color: "#43b89c"
accent_color: "#d8a84e"
background_color: "#eef3f8"
text_color: "#10233f"
---

# mdslides: Markdown to Presentation

This deck is both a **feature guide** and a rendering stress test. It uses
ordinary Markdown, local images, code, tables, multiple heading levels, and
Mermaid diagrams.

## 1. Text, inline styling, and links

Markdown supports **bold**, *italic*, ~~strikethrough~~, inline code such as
`--page-size`, and [clickable links](https://example.com/). It also handles
symbols and punctuation: € £ → × • “curly quotes”.

### Heading hierarchy

#### Fourth-level heading

##### Fifth-level heading

###### Sixth-level heading

Smaller headings remain readable within a slide. The first heading on a slide
controls the visual hierarchy; lower levels retain their natural order.

### Nested and numbered lists

- First-level bullet
  - Nested bullet
    - Third-level bullet
- Another first-level bullet

1. Ordered item one
2. Ordered item two
   1. Nested ordered item
3. Ordered item three

> Blockquotes receive a colored rule and a soft background.
>
> They support multiple paragraphs and **inline emphasis**.
>
> > Nested quotes remain indented.

---

## 2. Tables and long cell content

Tables support alignment, inline formatting, and wrapping:

| Feature | Example | Expected rendering |
|:--|:--:|--:|
| Inline code | ````--split h2```` | Comfortable line height |
| Emphasis | **Important** | Contrast follows theme |
| Long content | A sentence long enough to wrap within its column without covering the adjacent cells. | Still fits the slide |
| Local link | [Project README](../README.md) | Clickable PDF link |

### Dense table stress check

| Stage | Owner | Status | Next action |
|:--|:--|:--|:--|
| Discover | Product | Complete | Confirm user needs |
| Design | Design | In progress | Review the prototype |
| Build | Engineering | In progress | Ship the smallest slice |
| Validate | Research | Planned | Run five user sessions |
| Measure | Product | Planned | Compare the agreed measures |
| Improve | Team | Planned | Pick the next experiment |

Tables should stay within the slide width and keep all rows visible.

---

## 3. Images: cover and Markdown content

The cover portrait is set by front matter. This second image uses a relative
Markdown path, so the renderer must resolve it from this file's directory.

![The profile portrait, embedded as ordinary Markdown image content](../../../mdslides/profile.png)

The image is constrained to the slide area and centered without changing its
aspect ratio. A custom image can also be selected with `--profile-image PATH`.

## 4. Code blocks and horizontal rules

Inline command examples such as `mdslides plan.md --split h2` remain distinct
from fenced source:

```sh
mdslides plan.md \
  --theme forest \
  --primary-color '#18765c' \
  --page-size 4:3 \
  --open
```

The fenced block below contains a line that looks like a slide separator.
It must stay inside the code block:

```text
release: 1.0
---
notes: this is data, not a slide break
```

An ordinary horizontal rule separates this paragraph from the code examples:

---

## 5. Mermaid diagrams

Mermaid blocks render to image assets in a single Mermaid CLI invocation.
Diagram colors follow the selected presentation theme.

```mermaid
flowchart LR
    A[New request] --> B[Assign one owner]
    B --> C[Write the next action]
    C --> D{Blocked?}
    D -- No --> E[Move the work forward]
    D -- Yes --> F[Name the blocker]
    F --> G[Agree on help]
    G --> C
```

### Sequence diagram

```mermaid
sequenceDiagram
    participant Person
    participant Team
    participant Board
    Person->>Team: Share a request
    Team->>Board: Record owner and next action
    Board-->>Team: Show current status
    Team-->>Person: Send a clear update
```

Use `--mermaid code` to show Mermaid source as text when Mermaid CLI is not
installed. `--diagram-scale 1`, `--diagram-scale 2`, and `--diagram-scale 3` select raster resolution.

## 6. Slide density and content fitting

This section deliberately adds more content than a typical slide. It checks
that dense copy, lists, and tables scale down to the available slide height
instead of clipping at the bottom.

- A slide can contain multiple paragraphs.
- Nested structures need to preserve their indentation.
- Long words and URLs should wrap instead of running off the page.
- Fenced code should preserve spacing and remain legible.
- Inline images should stay within the slide boundaries.
- The footer and page number should remain outside the content area.
- The renderer should fit content without creating a blank extra page.

| Check | Desired result |
|:--|:--|
| Long paragraphs | Wrap inside the content width |
| Images | Preserve aspect ratio |
| Footer | Stay near the bottom edge |
| Page number | Stay in the lower-right corner |
| Large content | Scale down only when needed |

If a slide becomes too dense, split it at a heading or slide separator rather than
reducing the presentation's font size globally.

## 7. Command-line feature map

`mdslides --help` shows concise usage; `man mdslides` has the complete manual.
The main controls can be combined or moved into YAML front matter.

| Control | Options |
|:--|:--|
| Theme | `pitch`, `forest`, `violet`, `paper` |
| Aspect ratio | `16:9`, `4:3`, `A4`, `letter` |
| Slide splitting | `auto`, `separator`, `h1`, `h2`, `h3`, `blocks`, `none` |
| Brand colors | Primary, secondary, accent, background, text |
| Cover | Title, subtitle, author, profile image |
| Layout | Font family, font size, footer, page numbers |
| Diagrams | Mermaid render or code; scale 1, 2, or 3 |
| Inputs and output | Multiple inputs, `-o`, and `--open` |

# 8. Example commands

```sh
# The defaults and front matter create the main showcase PDF
mdslides ~/.local/share/doc/mdslides/examples/mdslides-showcase.md

# Alternate theme, custom colors, a portrait, and 4:3 output
mdslides deck.md --theme violet --primary-color '#7048a8' \
  --profile-image ./portrait.png --page-size 4:3 --font-size 16

# Use Markdown's level-two headings as slide boundaries
mdslides deck.md --split h2 --open

# Hide branding and pagination, and show Mermaid source
mdslides deck.md --no-profile-image --no-author \
  --no-page-numbers --mermaid code
```

The examples are intended to be edited: replace this content with your own
Markdown, choose a theme and split rule, and render again.

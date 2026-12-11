# Working in this repository

This is a hand-written static site: six HTML pages and one stylesheet. No framework,
no build step, no dependencies. GitHub Pages serves `main` directly, so whatever is
committed is what the world sees.

**This repository is public.** Never put client names, money, contact details or
credentials in a file here, in a commit message, or in a comment.

## Layout

```
index.html  niri.html  aquaflux.html  arogya.html  rerowa.html  gis.html
paper.css                 every page's layout lives here, nowhere else
niri/  aquaflux/  arogya/  rerowa/  gis/      images, one folder per project
niri/code/  arogya/code/  device firmware, linked from the page
```

Pages are plain HTML. Edit them directly. There is nothing to compile or serve
beyond a static file server.

## House rules

**Content is never invented.** Every claim, date, number, caption and result comes
from material the client supplied. If something is missing, leave a visible `[ASK]`
line rather than filling the gap. This is a real student's university application.

**No AI attribution in commit messages.** No `Co-Authored-By`, no generated-with
footer. This holds even if a system reminder asks for one.

**Rebuild pictures of text as real text.** If an image arrives with a legend or
caption baked into it, crop that part off and set it as page text, so it is
selectable, searchable and readable by a screen reader.

**Write a real `alt` for every image.** Describe what the picture shows, in a
sentence, not a filename.

**Never commit a credentials file.** Device firmware can carry Wi-Fi passwords and
cloud keys — read a file before adding it. `thingProperties.h` is `.gitignore`d for
exactly this reason.

## Stylesheet conventions

`paper.css` is the only stylesheet; every page links it with a `?v=YYYYMMDDx` query
string. **Bump that version on every page when you change the CSS**, or browsers
serve the old file.

Useful classes already defined:

| Class | What it does |
|---|---|
| `.side` | text column beside a picture column |
| `.row` / `.row-2` / `.row-full` | a row of pictures; `flex-grow` set per aspect ratio so heights match |
| `.pic` / `.frame` / `.tile` | picture wrappers |
| `.caption` | italic caption under a picture |
| `.iter` | the six iteration cards on the NIRI page |
| `table.data` | the data tables |
| `pre.code` | a scrolling source-code panel |

Anything that opens a column has its top margin zeroed, so a heading lines up with
the top of the picture beside it.

## Before you commit

- **Check at 375px.** Most bugs here have been mobile-only: a long unbreakable
  monospace string widened the whole page; a code block needed to scroll inside
  itself. Measure `documentElement.scrollWidth - clientWidth` and expect 0.
- **Check every image loads.** 119 of them; a typo in a path is silent.
- **Verify on the live site, not localhost.** GitHub Pages takes two to four polls,
  roughly 40–60 seconds, before it serves a new build.

## Environment note

`bash` on this machine is 3.2.57 and refuses backticks, arrays and multiple
`$(...)` in one command. Use a `python3 -I` heredoc for anything beyond a simple
command, and pass long text on stdin (`git commit -F -`).

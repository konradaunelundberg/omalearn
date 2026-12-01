"""List and fetch justinmath.com posts for the clean-room spec work.

    python3 tools/cleanroom/justinmath.py list [word ...]   # slugs from the sitemap, filtered
    python3 tools/cleanroom/justinmath.py fetch <slug> ...  # save as reference/justinmath/<slug>.md

Copies go to reference/ (git-ignored, never published). One request per second.
"""
import html.parser, os, re, sys, time, urllib.request

SITE = "https://justinmath.com"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "reference", "justinmath")
AGENT = "Mozilla/5.0 (compatible; research-reader)"

def get(url):
    req = urllib.request.Request(url, headers={"User-Agent": AGENT})
    with urllib.request.urlopen(req, timeout=30) as r:
        return r.read().decode("utf-8", "replace")

def slugs():
    xml = get(f"{SITE}/sitemap.xml")
    out = []
    for loc in re.findall(r"<loc>([^<]+)</loc>", xml):
        s = loc.replace(SITE, "").replace("https://www.justinmath.com", "").strip("/")
        if s and "/" not in s and not s.endswith(".html"):
            out.append(s)
    return sorted(set(out))

class Text(html.parser.HTMLParser):
    """Keeps the article text: headings, paragraphs, list items, block quotes."""
    BLOCK = {"p", "h1", "h2", "h3", "h4", "li", "blockquote", "pre", "tr"}
    SKIP = {"script", "style", "nav", "footer", "header", "aside"}
    def __init__(self):
        super().__init__(); self.parts, self.skip, self.title = [], 0, ""
        self._in_title = False
    def handle_starttag(self, tag, attrs):
        if tag in self.SKIP: self.skip += 1
        if tag == "title": self._in_title = True
        if tag in self.BLOCK: self.parts.append("\n\n" + ("#" * int(tag[1]) + " " if tag in {"h1", "h2", "h3", "h4"} else "- " if tag == "li" else ""))
    def handle_endtag(self, tag):
        if tag in self.SKIP and self.skip: self.skip -= 1
        if tag == "title": self._in_title = False
    def handle_data(self, data):
        if self._in_title: self.title += data
        elif not self.skip: self.parts.append(data)

def fetch(slug):
    page = get(f"{SITE}/{slug}/")
    date = re.search(r'datetime="([0-9-]+)', page) or re.search(r'"datePublished":\s*"([0-9-]+)', page)
    t = Text(); t.feed(page)
    body = re.sub(r"\n{3,}", "\n\n", "".join(t.parts)).strip()
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, f"{slug}.md"), "w") as f:
        f.write(f"<!-- {SITE}/{slug}/ fetched {time.strftime('%Y-%m-%d')} -->\n")
        f.write(f"# {t.title.strip()}\n\nPublished: {date.group(1) if date else 'unknown'}\n\n{body}\n")
    return t.title.strip()

def main():
    cmd, args = (sys.argv[1], sys.argv[2:]) if len(sys.argv) > 1 else ("", [])
    if cmd == "list":
        for s in slugs():
            if not args or any(w in s for w in args):
                print(s)
    elif cmd == "fetch" and args:
        for i, s in enumerate(args):
            if i: time.sleep(1)
            try:
                print(f"{s}: {fetch(s)}")
            except Exception as e:
                print(f"{s}: FAILED {e}", file=sys.stderr)
    else:
        print(__doc__); sys.exit(2)

if __name__ == "__main__":
    main()

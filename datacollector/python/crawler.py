"""Collect web pages or Wikipedia search results and emit structured records."""

import argparse
from collections import deque
from html.parser import HTMLParser
import json
import sys
import time
from urllib.parse import urlencode, urldefrag, urljoin, urlsplit
from urllib.error import HTTPError
from urllib.request import HTTPRedirectHandler, Request, build_opener
from urllib.robotparser import RobotFileParser

from json_bridge import write_records

USER_AGENT = "NeuralEngineCrawler/1.0"
MAX_RESPONSE_BYTES = 8 * 1024 * 1024


class PageParser(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.title = []
        self.text = []
        self.links = []
        self.hidden = 0
        self.in_title = False

    def handle_starttag(self, tag, attrs):
        if tag in ("script", "style", "noscript"):
            self.hidden += 1
        elif tag == "title":
            self.in_title = True
        elif tag == "a":
            href = dict(attrs).get("href")
            if href:
                self.links.append(href)

    def handle_endtag(self, tag):
        if tag in ("script", "style", "noscript") and self.hidden:
            self.hidden -= 1
        elif tag == "title":
            self.in_title = False

    def handle_data(self, data):
        if self.in_title:
            self.title.append(data)
        elif not self.hidden:
            self.text.append(data)


def origin(url):
    parts = urlsplit(url)
    if parts.scheme not in ("http", "https") or not parts.hostname or parts.username or parts.password:
        raise ValueError("expected an HTTP(S) URL without credentials")
    port = parts.port or (443 if parts.scheme == "https" else 80)
    return parts.scheme, parts.hostname.lower(), port


class SameOriginRedirect(HTTPRedirectHandler):
    def __init__(self, allowed_origin):
        self.allowed_origin = allowed_origin
        self.robots = None

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if origin(newurl) != self.allowed_origin:
            raise ValueError("cross-origin redirect is not allowed")
        if self.robots and not self.robots.can_fetch(USER_AGENT, newurl):
            raise ValueError(f"robots.txt disallows {newurl}")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def fetch(opener, url):
    request = Request(url, headers={"User-Agent": USER_AGENT})
    with opener.open(request, timeout=15) as response:
        data = response.read(MAX_RESPONSE_BYTES + 1)
        if len(data) > MAX_RESPONSE_BYTES:
            raise ValueError("response exceeds size limit")
        charset = response.headers.get_content_charset() or "utf-8"
        return data.decode(charset, errors="replace"), response.geturl()


def crawl_web(start_url, limit, depth, delay, respect_robots):
    allowed_origin = origin(start_url)
    redirects = SameOriginRedirect(allowed_origin)
    opener = build_opener(redirects)
    robots = None
    if respect_robots:
        parts = urlsplit(start_url)
        robots_url = f"{parts.scheme}://{parts.netloc}/robots.txt"
        robots = RobotFileParser()
        try:
            contents, _ = fetch(opener, robots_url)
        except HTTPError as exc:
            if exc.code in (404, 410):
                contents = ""
            else:
                raise
        robots.parse(contents.splitlines())
        redirects.robots = robots

    pending = deque([(urldefrag(start_url)[0], 0)])
    seen = set()
    records = []
    while pending and len(records) < limit:
        url, current_depth = pending.popleft()
        if url in seen:
            continue
        seen.add(url)
        if robots and not robots.can_fetch(USER_AGENT, url):
            raise ValueError(f"robots.txt disallows {url}")
        if records and delay:
            time.sleep(delay)
        html, final_url = fetch(opener, url)
        parser = PageParser()
        parser.feed(html)
        title = " ".join(" ".join(parser.title).split())
        content = " ".join(" ".join(parser.text).split())
        if not title or not content:
            raise ValueError(f"page has no title or text: {final_url}")
        records.append({"url": final_url, "title": title, "content": content, "source": "web"})
        if current_depth < depth:
            for link in parser.links:
                candidate = urldefrag(urljoin(final_url, link))[0]
                try:
                    same_origin = origin(candidate) == allowed_origin
                except ValueError:
                    continue
                if same_origin and candidate not in seen:
                    pending.append((candidate, current_depth + 1))
    return records


def crawl_wikipedia(query, limit, delay=1.5):
    params = {
        "action": "query", "generator": "search", "gsrsearch": query,
        "gsrlimit": min(limit, 50), "prop": "extracts|info",
        "explaintext": "1", "inprop": "url", "format": "json", "formatversion": "2",
    }
    opener = build_opener(SameOriginRedirect(origin("https://en.wikipedia.org")))
    records = []
    while len(records) < limit:
        response, _ = fetch(opener, "https://en.wikipedia.org/w/api.php?" + urlencode(params))
        payload = json.loads(response)
        if "error" in payload:
            raise ValueError("Wikipedia API error: " + str(payload["error"]))
        for page in payload.get("query", {}).get("pages", []):
            records.append({
                "url": page["canonicalurl"],
                "title": page["title"],
                "content": page["extract"],
                "source": "wikipedia",
            })
        if "continue" not in payload:
            break
        if not payload.get("query", {}).get("pages"):
            raise ValueError("Wikipedia returned continuation without results")
        params.update(payload["continue"])
        params["gsrlimit"] = min(limit - len(records), 50)
        if len(records) < limit and delay:
            time.sleep(delay)
    return records[:limit]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--query", required=True)
    parser.add_argument("--source", choices=("web", "wikipedia"), required=True)
    parser.add_argument("--limit", type=int, default=1)
    parser.add_argument("--depth", type=int, default=0)
    parser.add_argument("--delay", type=float, default=1.5)
    parser.add_argument("--ignore-robots", action="store_true")
    args = parser.parse_args()
    if args.limit < 1 or args.depth < 0 or args.delay < 0:
        parser.error("limit must be positive; depth and delay must be non-negative")
    try:
        if args.source == "web":
            records = crawl_web(args.query, args.limit, args.depth, args.delay, not args.ignore_robots)
        else:
            records = crawl_wikipedia(args.query, args.limit, args.delay)
        write_records(records, sys.stdout.buffer)
    except (OSError, ValueError, KeyError) as exc:
        print(f"crawler: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

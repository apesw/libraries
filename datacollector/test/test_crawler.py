import io
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import subprocess
import sys
import threading
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))
import crawler
import json_bridge


class CrawlerTest(unittest.TestCase):
    def test_web_crawl_obeys_depth_and_origin(self):
        pages = {
            "http://example.test/": '<title>First</title><p>Hello</p><a href="/two">Next</a>'
                                    '<a href="http://other.test/">External</a>',
            "http://example.test/two": '<title>Second</title><p>World</p>',
        }

        def fetch(_opener, url):
            return pages[url], url

        with patch.object(crawler, "fetch", side_effect=fetch):
            one = crawler.crawl_web("http://example.test/", 10, 0, 0, False)
            both = crawler.crawl_web("http://example.test/", 10, 1, 0, False)
        self.assertEqual([item["title"] for item in one], ["First"])
        self.assertEqual([item["title"] for item in both], ["First", "Second"])

    def test_wikipedia_results_are_json_decoded(self):
        payload = {"query": {"pages": [
            {"canonicalurl": "https://en.wikipedia.org/wiki/Test", "title": "Test", "extract": "Text"}
        ]}}
        with patch.object(crawler, "fetch", return_value=(json.dumps(payload), "")):
            records = crawler.crawl_wikipedia("test", 1)
        self.assertEqual(records[0]["content"], "Text")
        self.assertEqual(records[0]["source"], "wikipedia")

    def test_json_bridge_preserves_unicode_and_newlines(self):
        records = json_bridge.load_records(io.StringIO(
            '[{"url":"u","title":"é","content":"a\\nb","source":"web"}]'
        ))
        output = io.BytesIO()
        json_bridge.write_records(records, output)
        self.assertEqual(output.getvalue(), b"1\nu2\n\xc3\xa93\na\nb3\nweb")

    def test_command_reads_page_and_respects_robots(self):
        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                if self.path == "/robots.txt":
                    body = b"User-agent: *\nDisallow: /blocked\n"
                elif self.path == "/":
                    body = b"<title>Page</title><p>Content</p>"
                else:
                    self.send_error(404)
                    return
                self.send_response(200)
                self.end_headers()
                self.wfile.write(body)

            def log_message(self, format, *args):
                pass

        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        try:
            base_url = f"http://127.0.0.1:{server.server_port}"
            script = Path(crawler.__file__)
            command = [sys.executable, str(script), "--source", "web", "--query"]
            result = subprocess.run(command + [base_url + "/"], capture_output=True, check=True)
            url = (base_url + "/").encode()
            self.assertEqual(result.stdout, str(len(url)).encode() + b"\n" + url +
                             b"4\nPage7\nContent3\nweb")
            blocked = subprocess.run(command + [base_url + "/blocked"], capture_output=True)
            self.assertNotEqual(blocked.returncode, 0)
            self.assertIn(b"robots.txt disallows", blocked.stderr)
        finally:
            server.shutdown()
            thread.join()
            server.server_close()


if __name__ == "__main__":
    unittest.main()

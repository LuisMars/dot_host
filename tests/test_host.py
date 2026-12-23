# SPDX-License-Identifier: GPL-3.0-or-later
from http.client import HTTPConnection
from pathlib import Path
import json
import runpy
import tempfile
import threading
import unittest
from preview import COMP, ROOT, preview

generate = runpy.run_path(str(COMP/'embed.py'))['generate']

class HostTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = preview()
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join()

    def get(self, path, status=200):
        c = HTTPConnection(*self.server.server_address, timeout=3)
        try:
            c.request('GET',path)
            r = c.getresponse()
            self.assertEqual(status,r.status,path)
            return r.headers.get_content_type(),r.read()
        finally:
            c.close()

    def test_assets(self):
        for f in (ROOT/'www').rglob('*'):
            if f.is_file():
                self.assertEqual(f.read_bytes(), self.get('/'+f.relative_to(ROOT/'www').as_posix())[1])
        self.assertEqual(self.get('/'),self.get('/index.html?v=1'))
        self.assertEqual(self.get('/')[0],'text/html')
        self.assertEqual(self.get('/style.css')[0],'text/css')
        self.assertEqual(self.get('/app.js')[0],'text/javascript')
        for path in ['/main/app_main.c','/missing','/index.html/','/APP.js']:
            self.get(path,404)

    def test_status(self):
        mime,body=self.get('/api/status')
        self.assertEqual(mime,'application/json')
        self.assertEqual(set(json.loads(body)),{'value','uptime'})

    def test_packaging(self):
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp)
            with self.assertRaises(ValueError): generate(d)
            (d/'index.html').write_text('ok')
            (d/'img').mkdir()
            (d/'img/mark.png').write_bytes(b'\x00\xff\x00')
            code=generate(d)
            self.assertIn('0,255,0,',code)
            self.assertIn('/img/mark.png',code)
            for name in ['config.env','.notes.html','a b.js']:
                (d/name).touch()
                with self.assertRaises(ValueError): generate(d)
                (d/name).unlink()
            (d/'alias.html').symlink_to('index.html')
            with self.assertRaises(ValueError): generate(d)

if __name__ == '__main__':
    unittest.main()

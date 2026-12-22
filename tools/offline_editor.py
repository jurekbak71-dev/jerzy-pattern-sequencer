#!/usr/bin/env python3
"""Bundle the existing editor into a single offline HTML file."""
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
src = root / 'editor'
modules = ['project.mjs', 'transport.mjs', 'mpc-export.mjs', 'app.mjs']
js = '\n'.join(re.sub(r'^export ', '', re.sub(r'^import .*?;\n', '', (src / f).read_text(), flags=re.M), flags=re.M) for f in modules)
assert not re.search(r'^(?:import|export) ', js, re.M)
assert '</script' not in js.lower()
html = (src / 'index.html').read_text()
assert '<link rel="stylesheet" href="style.css">' in html
assert '<script type="module" src="app.mjs"></script>' in html
html = html.replace('<link rel="stylesheet" href="style.css">', '<style>\n' + (src / 'style.css').read_text() + '\n</style>')
html = html.replace('<script type="module" src="app.mjs"></script>', '<script type="module">\n' + js + '\n</script>')
Path(sys.argv[1]).write_text(html, encoding='utf-8')

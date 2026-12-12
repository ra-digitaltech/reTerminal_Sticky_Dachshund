"""Generate original, DRM-free sample books for host and microSD smoke tests."""
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile

TEXT = (
    "At the edge of the garden, a little dachshund watched the morning rain. "
    "When the clouds lifted, she followed a trail of wet pawprints to a bench. "
    "Someone had left a book there, wrapped in a blue ribbon. "
    "She settled under the bench and waited for its owner.\n\n"
)

output = Path(sys.argv[1])
output.mkdir(parents=True, exist_ok=True)
(output / "Sticky Library Test.txt").write_text(TEXT * 16, encoding="utf-8")
with ZipFile(output / "Sticky Library Test.epub", "w", ZIP_DEFLATED) as book:
    book.writestr("mimetype", "application/epub+zip", ZIP_STORED)
    book.writestr("META-INF/container.xml", """<?xml version="1.0"?>
<container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container">
<rootfiles><rootfile full-path="package.opf" media-type="application/oebps-package+xml"/></rootfiles>
</container>""")
    book.writestr("package.opf", """<?xml version="1.0"?>
<package xmlns="http://www.idpf.org/2007/opf" version="3.0" unique-identifier="id">
<metadata xmlns:dc="http://purl.org/dc/elements/1.1/">
<dc:identifier id="id">urn:sticky:reader:fixture</dc:identifier>
<dc:title>After the Rain</dc:title><dc:language>en</dc:language>
<meta property="dcterms:modified">2026-12-12T00:00:00Z</meta>
</metadata><manifest>
<item id="nav" href="nav.xhtml" media-type="application/xhtml+xml" properties="nav"/>
<item id="one" href="one.xhtml" media-type="application/xhtml+xml"/>
<item id="two" href="two.xhtml" media-type="application/xhtml+xml"/>
</manifest><spine><itemref idref="one"/><itemref idref="two"/></spine></package>""")
    book.writestr("nav.xhtml", """<html xmlns="http://www.w3.org/1999/xhtml"
 xmlns:epub="http://www.idpf.org/2007/ops"><head><title>Contents</title></head>
<body><nav epub:type="toc"><ol><li><a href="one.xhtml">After the Rain</a></li>
<li><a href="two.xhtml">The Blue Ribbon</a></li></ol></nav></body></html>""")
    for filename, title, text, count in [
        ("one.xhtml", "After the Rain", TEXT.strip(), 12),
        ("two.xhtml", "The Blue Ribbon", "That evening, she found the book again.", 1),
    ]:
        paragraphs = f"<p>{text}</p>" * count
        book.writestr(filename, f"""<html xmlns="http://www.w3.org/1999/xhtml">
<head><title>{title}</title></head><body><h1>{title}</h1>{paragraphs}</body></html>""")


from pathlib import Path

root = Path(__file__).resolve().parent.parent

html_path = root / "web" / "index.html"
output_path = root / "src" / "tasks" / "web_page.h"

html = html_path.read_bytes()

values = ", ".join(str(byte) for byte in html)

content = (
    "#ifndef WEB_PAGE_H\n"
    "#define WEB_PAGE_H\n\n"
    f"static const unsigned char WEB_PAGE[] = {{{values}}};\n"
    f"static const unsigned int WEB_PAGE_LEN = {len(html)};\n\n"
    "#endif\n"
)

output_path.write_text(content, encoding="utf-8")

print(f"Generated: {output_path}")
print(f"HTML size: {len(html)} bytes")

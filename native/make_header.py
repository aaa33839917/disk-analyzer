#!/usr/bin/env python3
"""把仓库根目录的 index.html 内嵌成 native/index_html.h。

Windows 原生版用 WebView2 的 NavigateToString 加载页面，需要把整份 HTML
编译进 exe。前端只有一份（../index.html），改完前端后跑一次本脚本即可。

用法:
    python3 native/make_header.py
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "index.html"
OUT = ROOT / "native" / "index_html.h"

TERMINATOR = ")HTMLRAW\""


def main() -> int:
    html = SRC.read_text(encoding="utf-8")
    if TERMINATOR in html:
        raise SystemExit("index.html 含有 C++ 原始字符串终止符，无法内嵌")

    content = "\n".join([
        "// 由 native/make_header.py 从 ../index.html 生成，请勿手改。",
        "// 重新生成: python3 native/make_header.py",
        "#ifndef INDEX_HTML_H",
        "#define INDEX_HTML_H",
        "",
        'static const char INDEX_HTML[] = R"HTMLRAW(' + html + ')HTMLRAW";',
        "",
        "#endif  // INDEX_HTML_H",
        "",
    ])
    OUT.write_text(content, encoding="utf-8")
    print("已生成 %s（%d 字节 HTML）" % (OUT.relative_to(ROOT), len(html)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

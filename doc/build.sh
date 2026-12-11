#!/bin/sh
# Builds NcurSwing-Manual.pdf from the Markdown chapters (needs pandoc and Google Chrome/Chromium).
# PANDOC=/path/to/pandoc ./build.sh to use a pandoc that is not in the PATH.
set -e
cd "$(dirname "$0")"
: > manual.md
for f in 01.md 02.md 03.md 04.md 05.md; do cat "$f" >> manual.md; printf '\n\n' >> manual.md; done
sed -i '1,4d' manual.md
"${PANDOC:-pandoc}" ${PANDOC_DATA:+--data-dir="$PANDOC_DATA"} manual.md -f markdown -t html5 --standalone --toc --toc-depth=2 \
  --metadata title="NcurSwing User Manual" --metadata toc-title="Contents" \
  -c manual.css -B title.html --highlight-style=pygments -o manual.html
CHROME=$(command -v google-chrome || command -v chromium || command -v chromium-browser)
"$CHROME" --headless=new --no-sandbox --disable-gpu --no-pdf-header-footer \
  --print-to-pdf=NcurSwing-Manual.pdf "file://$PWD/manual.html" 2>/dev/null

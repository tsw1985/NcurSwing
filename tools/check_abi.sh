#!/bin/sh
# Compares the shared library with the saved ABI baselines of its major version.
#   tools/check_abi.sh build/libnswing.so.1.0.0 abi/libnswing-1.*.so.xz
# (each baseline is the library of a release, compressed; abidiff reads its debug information)
# New functions are allowed. A removed or changed function or variable, or a changed public
# struct, fails: a program built against that baseline could crash with this library.
library="$1"
shift
failed=0
for baseline in "$@"; do
    name=$(basename "$baseline" .so.xz)
    mkdir -p build/abi
    xz -d -c "$baseline" > "build/abi/$name.so"
    report="build/abi/$name.txt"
    abidiff --suppressions tools/abi.suppr "build/abi/$name.so" "$library" > "$report"
    code=$?
    # abidiff exit code: 1 = error, 2 = usage error, 4 = ABI change, 8 = incompatible change
    broken=0
    if [ $((code & 3)) -ne 0 ] || [ $((code & 8)) -ne 0 ]; then
        broken=1
    fi
    if [ $((code & 4)) -ne 0 ]; then
        if ! grep -qE '^Functions changes summary: 0 Removed, 0 Changed' "$report"; then
            broken=1
        fi
        if ! grep -qE '^Variables changes summary: 0 Removed, 0 Changed' "$report"; then
            broken=1
        fi
    fi
    if [ $broken -eq 1 ]; then
        echo "check-abi: INCOMPATIBLE with $baseline:"
        cat "$report"
        failed=1
    else
        echo "check-abi: compatible with $baseline"
    fi
done
exit $failed

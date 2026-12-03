#!/usr/bin/env bash
set -euo pipefail
demo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
in_place=0
if [[ "${1:-}" == "--in-place" ]]; then
    in_place=1
fi

hc="${HASHCLASH_DIR:-/tmp/hashclash-static/hashclash-static-release-v1.2b}"
if [[ ! -x "$hc/bin/md5_fastcoll" ]]; then
    mkdir -p /tmp/hashclash-static
    curl -L --fail -o /tmp/hashclash-static/hashclash.tar.gz \
        https://github.com/cr-marcstevens/hashclash/releases/download/hashclash-static-release-v1.2b/hashclash-static-release-v1.2b.tar.gz
    tar xzf /tmp/hashclash-static/hashclash.tar.gz -C /tmp/hashclash-static
    rm -f /tmp/hashclash-static/hashclash.tar.gz
fi

if [[ "$in_place" -eq 1 ]]; then
    out_dir="$demo_dir"
else
    out_dir="$(mktemp -d)"
    trap 'rm -rf "$out_dir"' EXIT
fi

"$hc/bin/md5_fastcoll" -q -p "$demo_dir/prefix.png" -o "$out_dir/png1.png" "$out_dir/png2.png"
md5sum "$out_dir/png1.png" "$out_dir/png2.png"

python3 - "$out_dir" <<'PY'
import struct, zlib, pathlib, hashlib, sys

out_dir = pathlib.Path(sys.argv[1])
digests = []
for name in ("png1.png", "png2.png"):
    data = (out_dir / name).read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos = 8
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        crc = struct.unpack(">I", data[pos + 8 + length:pos + 12 + length])[0]
        assert crc == zlib.crc32(data[pos + 4:pos + 8 + length]) & 0xffffffff
        pos += 12 + length
        if kind == b"IEND":
            break
    d = hashlib.md5(data).hexdigest()
    digests.append(d)
    print(name, "valid PNG; md5", d)
assert digests[0] == digests[1], "MD5 mismatch"
PY

if [[ "$in_place" -eq 0 ]]; then
    echo "committed PNGs:"
    md5sum "$demo_dir/png1.png" "$demo_dir/png2.png"
fi

#!/usr/bin/env bash
# Build the lightweight LG variant with Clang and the openlgtv sysroot.
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${WEBOS_SDK:?Point WEBOS_SDK at the extracted arm-webos-linux-gnueabi_sdk-buildroot directory}"
sdk=$(cd "$WEBOS_SDK" && pwd)
sysroot="$sdk/arm-webos-linux-gnueabi/sysroot"
gcc="$sdk/lib/gcc/arm-webos-linux-gnueabi/14.2.0"
version=$(cat tools/lg-local/VERSION)
[[ "$version" =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$ ]] || { echo "Invalid LG version" >&2; exit 1; }
out="$PWD/build/lg-local"
mkdir -p "$out"
work=$(mktemp -d "$out/stage.XXXXXX")
trap 'rm -rf "$work"' EXIT
export ARES="${NUVIO_ARES_PACKAGE:-$(command -v ares-package || true)}"
[ -x "$ARES" ] || { echo 'Set NUVIO_ARES_PACKAGE to the absolute path of ares-package' >&2; exit 1; }
export NUVIO_PROPERTIES="${NUVIO_PROPERTIES:-$PWD/local.properties}"
[ -r "$NUVIO_PROPERTIES" ] || { echo 'Missing local.properties for the anonymous app client' >&2; exit 1; }
# Only nuvem.c needs the three client settings. Keep values off the command line.
python3 - "$work" "$version" <<'PY'
import json, os, re, sys
from pathlib import Path
work = Path(sys.argv[1])
info = json.loads(Path("deploy/app/appinfo.json").read_text())
assert info["id"] == "space.nuvio.native.legacy"
(work/"version.h").write_text(f'#define NV_VERSAO "{sys.argv[2]}"\n')
config = {}
for line in Path(os.environ["NUVIO_PROPERTIES"]).read_text().splitlines():
    name, _, value = line.partition("=")
    config[name] = value.strip()
owner=os.environ.get("NUVIO_OWNER_FILTER") or config.get("NUVIO_OWNER_FILTER","")
if (owner or os.environ.get("GITHUB_ACTIONS")) and not re.fullmatch("[0-9a-f]{64}",owner):
    sys.exit("Missing or invalid LG household filter")
(work/"owner.h").write_text("#define NV_BP_FILTER "+json.dumps(owner)+"\n")
with (work/"client.h").open("w") as header:
    for name, macro in (("NUVIO_SUPABASE_URL", "NV_SUPABASE_URL"),
                        ("TV_LOGIN_WEB_BASE_URL", "NV_TV_LOGIN_BASE"),
                        ("NUVIO_SUPABASE_ANON_KEY", "NV_SUPABASE_ANON_KEY")):
        if not config.get(name):
            sys.exit("Missing " + name)
        print("#define", macro, json.dumps(config[name]), file=header)
PY
flags=(-target armv7-linux-gnueabi -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=softfp
       --sysroot="$sysroot" -isystem "$sysroot/usr/include/SDL2" -O2 -std=gnu11
       -DNV_WEBOS -include "$work/version.h")
obj="$work/obj"
make -s -f tools/native-objects.mk -j"${JOBS:-6}" CC=clang OBJDIR="$obj" \
    SOURCES="$(echo src/*.c src/dts/*.c)" NATIVE_FLAGS="${flags[*]}"
clang "${flags[@]}" -include "$work/owner.h" -c src/bingepile.c -o "$obj/src/bingepile.o"
clang "${flags[@]}" -include "$work/client.h" -c src/nuvem.c -o "$obj/src/nuvem.o"
"${ZIG:-zig}" ld.lld --sysroot="$sysroot" -m armelf_linux_eabi -o "$work/nuvio-proto" \
    -dynamic-linker /lib/ld-linux.so.3 -L"$sysroot/usr/lib" -L"$sysroot/lib" -L"$gcc" \
    "$sysroot/usr/lib/crt1.o" "$sysroot/usr/lib/crti.o" "$gcc/crtbegin.o" \
    "$obj"/src/*.o "$obj"/src/dts/*.o --export-dynamic-symbol=pthread_create --exclude-libs=ALL \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lGLESv2 -lEGL -lrt -ldl -lpthread -lz -lm \
    --start-group -lgcc -lgcc_eh -lc --end-group "$gcc/crtend.o" "$sysroot/usr/lib/crtn.o" -s
bash tools/webos-abi-check.sh "$work/nuvio-proto"
# Stage tracked assets only. Leave the cross-platform version files untouched.
git ls-files -z deploy/app | COPYFILE_DISABLE=1 tar -cf - --null -T - | tar -xf - -C "$work"
mv "$work/nuvio-proto" "$work/deploy/app/"
python3 - "$work/deploy/app/appinfo.json" "$version" <<'PY'
import json, sys
from pathlib import Path
path = Path(sys.argv[1])
info = json.loads(path.read_text())
info["version"] = sys.argv[2]
path.write_text(json.dumps(info, indent=2) + "\n")
PY
# Reuse the upstream IPK packaging block including its mode and privacy checks.
sed -n '/^ARQ_DE_PESSOA=/,/^if \[ "\$1" = "--build" \]/p' tools/arm.sh > "$work/pack.sh"
grep -q '^if \[ "\$1" = "--build" ' "$work/pack.sh"
export NUVIO_RELEASE_OUT="$work" VARIANTE="" DTS_ENABLED=0 NV_P2P_DIR="" LIXO=""
(cd "$work" && TMPDIR="$work" bash -e pack.sh --ipk --build)
name=space.nuvio.native.legacy_${version}_arm.ipk
mv "$work/$name" "$out/"
(cd "$out" && shasum -a 256 "$name" > SHA256SUMS)
echo "Package ready in $out"

#!/bin/sh
BIN="${1:-./compresso}"
BIN="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 1

fail() {
    echo "FAIL: $1"
    exit 1
}

mkdir -p proj/sub/deep proj/empty_dir "proj/dir with space"
echo "hello world hello world" > proj/a.txt
: > proj/empty.txt
printf 'x' > proj/one.bin
head -c 65536 /dev/urandom > proj/rand64k.bin
head -c 65537 /dev/urandom > proj/rand64k1.bin
head -c 300000 /dev/zero > proj/zeros.bin
i=0
while [ $i -lt 20000 ]; do echo "compresso huffman block tree $i"; i=$((i + 1)); done > proj/sub/text.txt
head -c 200000 /dev/urandom | od -An -tu1 > proj/sub/deep/numbers.txt
cp proj/a.txt "proj/dir with space/a b.txt"
head -c 70000 /dev/urandom > single.bin

"$BIN" c proj proj.cmp > /dev/null || fail "compress folder"
"$BIN" x proj.cmp out > /dev/null || fail "extract folder"
diff -r proj out/proj > /dev/null || fail "folder round trip differs"
echo "ok   folder round trip"

"$BIN" c single.bin single.cmp > /dev/null || fail "compress single file"
"$BIN" x single.cmp out_single > /dev/null || fail "extract single file"
cmp single.bin out_single/single.bin || fail "single file round trip differs"
echo "ok   single file round trip"

mkdir dest
"$BIN" c single.bin dest > /dev/null || fail "compress into folder"
[ -f dest/single.bin.cmp ] || fail "archive not placed in folder"
"$BIN" x dest/single.bin.cmp out_dest > /dev/null || fail "extract from folder archive"
cmp single.bin out_dest/single.bin || fail "folder target round trip differs"
echo "ok   archive saved into a folder"

"$BIN" c single.bin > /dev/null || fail "compress with default name"
[ -f single.bin.cmp ] || fail "default archive name not used"
mkdir here && cd here && "$BIN" x ../single.bin.cmp > /dev/null || fail "extract to current folder"
cmp ../single.bin single.bin || fail "default extract differs"
cd ..
echo "ok   default names"

mkdir emptyroot
"$BIN" c emptyroot empty.cmp > /dev/null || fail "compress empty folder"
"$BIN" x empty.cmp out_empty > /dev/null || fail "extract empty folder"
[ -d out_empty/emptyroot ] || fail "empty folder not recreated"
echo "ok   empty folder"

cp -r proj proj_self
"$BIN" c proj_self proj_self/self.cmp > /dev/null || fail "archive inside folder"
"$BIN" x proj_self/self.cmp out_self > /dev/null || fail "extract self archive"
[ ! -e out_self/proj_self/self.cmp ] || fail "archive included itself"
echo "ok   archive inside its own folder"

"$BIN" x proj.cmp out > /dev/null 2>&1 && fail "should refuse existing output"
echo "ok   refuses to overwrite"

cp proj.cmp bad.cmp
printf '\377' | dd of=bad.cmp bs=1 seek=3000 conv=notrunc 2> /dev/null
"$BIN" x bad.cmp out_bad > /dev/null 2>&1 && fail "corruption not detected"
echo "ok   corruption detected"

head -c 5000 proj.cmp > trunc.cmp
"$BIN" x trunc.cmp out_trunc > /dev/null 2>&1 && fail "truncation not detected"
echo "ok   truncation detected"

"$BIN" x single.bin out_notarchive > /dev/null 2>&1 && fail "non-archive accepted"
echo "ok   non-archive rejected"

"$BIN" c does_not_exist missing.cmp > /dev/null 2>&1 && fail "missing input accepted"
echo "ok   missing input rejected"

echo "all end-to-end tests passed"

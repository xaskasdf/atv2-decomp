#!/bin/sh
# Download the GCC builds which compile the libraries, from the public releases of github.com/decompme/compilers,
# into compiler/ (ignored by git). They are 32-bit Linux programs: they need libc6-i386 on a 64-bit system.
# The Metrowerks compilers are commercial: you supply them, see docs/setup.md.
set -eu
cd "$(dirname "$0")/.."
url=https://github.com/decompme/compilers/releases/download/compilers
mkdir -p compiler

while read -r name sha; do
    if [ -e "compiler/$name" ]; then
        echo "there already: compiler/$name"
        continue
    fi
    curl -fsSL --retry 3 -o compiler/download.tar.xz "$url/$name.tar.xz"
    echo "$sha  compiler/download.tar.xz" | sha256sum -c --quiet
    mkdir "compiler/$name"
    tar -xJf compiler/download.tar.xz -C "compiler/$name"
    rm compiler/download.tar.xz
    echo "new: compiler/$name"
done <<'LIST'
ee-gcc2.96 0590d2ca9da8f5903889d66761220d14b47a8d14ba987ca53db84a1650a1fd0a
ee-gcc2.9-991111 99cb5db603cd985b50fc6851157020ad69489f2227309ccf825bd43ac7bc19dd
ee-gcc2.9-991111-01 ed684fd98f89d36b0121caab311052089103e3b36241fcef4338cc9ea41c75b8
LIST

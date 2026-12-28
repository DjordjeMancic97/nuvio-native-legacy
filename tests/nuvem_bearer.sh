#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cc -std=gnu11 -Isrc -O1 -Wall -Wextra -DNV_SUPABASE_URL='"https://fixture.invalid"' \
  -DNV_SUPABASE_ANON_KEY='"anonymous"' tests/nuvem_bearer.c src/nuvem.c -o "$work/test"
"$work/test"

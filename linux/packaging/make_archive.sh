#!/bin/sh
# Pack a staged install (DESTDIR=<stage> cmake --install) into the release
# archive, meant to be extracted at the root by root:
#   sudo tar -xzf seekerd-<version>-linux-<arch>.tar.gz -C /
# Usage: make_archive.sh <stage> <output directory>; prints the archive path.
#
# Only files go in, never directories: extracting a directory entry over
# /, /usr or /etc would reset its owner and mode. Owner forced to root, since
# the files are staged by an unprivileged user. Needs GNU tar.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
stage=$1
out_dir=$2
version=$("$here/../../.github/scripts/project_version.sh" "$here/../CMakeLists.txt")
archive="$out_dir/seekerd-$version-linux-$(uname -m).tar.gz"
list=$(mktemp)
trap 'rm -f "$list"' EXIT

(cd "$stage" && find . \( -type f -o -type l \) | sort) > "$list"
if [ ! -s "$list" ]; then
  echo "nothing staged in $stage" >&2
  exit 1
fi
mkdir -p "$out_dir"
tar -czf "$archive" -C "$stage" --owner=0 --group=0 --numeric-owner \
  --no-recursion -T "$list"
echo "$archive"

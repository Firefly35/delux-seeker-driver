#!/bin/sh
# Print the VERSION given to project() in a CMakeLists.txt, e.g. 1.0.0.
# Fails if there is none, so that a malformed file never yields an empty
# version.
set -eu
version=$(sed -nE 's/^project\([A-Za-z0-9_]+ VERSION ([0-9]+\.[0-9]+\.[0-9]+)[ )].*/\1/p' "$1")
if [ -z "$version" ]; then
  echo "no project() VERSION in $1" >&2
  exit 1
fi
echo "$version"

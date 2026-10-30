#!/bin/sh
# Builds seekerd and runs the end-to-end test (tests/e2e_uinput.cpp) in a
# privileged Ubuntu container. Needs a Docker whose Linux kernel has uinput
# (Colima's VM does). The repository is mounted read-only; the VM's /dev is
# mounted so that devices created during the test show up in the container.
set -eu
repo=$(cd "$(dirname "$0")/../.." && pwd)
exec docker run --rm --privileged -v /dev:/dev -v "$repo":/src:ro ubuntu:24.04 sh -c '
  set -e
  apt-get update -qq >/dev/null
  DEBIAN_FRONTEND=noninteractive apt-get install -y -qq cmake g++ >/dev/null
  cmake -S /src/linux -B /build -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build /build -j4 >/dev/null
  /build/e2e_uinput /build/seekerd'

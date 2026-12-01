#!/bin/sh
# Builds SeekerDriver-<version>.pkg from an existing build directory:
#   packaging/build_pkg.sh <build dir> <version>
# Payload: seekerd and its catalogs in /usr/local, Seeker Panel in
# /Applications, the login agent in /Library/LaunchAgents.
set -eu
build=$(cd "$1" && pwd)
version=$2
here=$(cd "$(dirname "$0")" && pwd)
source_dir=$(dirname "$here")
stage="$build/pkg-root"
rm -rf "$stage"

cmake --install "$build" --prefix "$stage/usr/local" >/dev/null
install -m 755 "$here/uninstall.sh" "$stage/usr/local/share/seekerd/uninstall.sh"
mkdir -p "$stage/Applications" "$stage/Library/LaunchAgents"
cp -R "$build/SeekerPanel.app" "$stage/Applications/"
install -m 644 "$source_dir/launchd/io.github.firefly35.seekerd.plist" \
  "$stage/Library/LaunchAgents/"

# Keep the app where it is installed: a relocatable bundle would be updated
# wherever a copy of it is found on the disk.
components="$build/pkg-components.plist"
pkgbuild --analyze --root "$stage" "$components" >/dev/null
plutil -replace 0.BundleIsRelocatable -bool NO "$components"

pkgbuild --root "$stage" --component-plist "$components" \
  --scripts "$here/scripts" --identifier io.github.firefly35.seekerd \
  --version "$version" --install-location / "$build/seekerd-component.pkg" \
  >/dev/null
productbuild --package "$build/seekerd-component.pkg" \
  "$build/SeekerDriver-$version.pkg" >/dev/null
rm "$build/seekerd-component.pkg"
echo "$build/SeekerDriver-$version.pkg"

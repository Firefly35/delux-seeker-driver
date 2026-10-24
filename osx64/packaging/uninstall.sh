#!/bin/sh
# Removes seekerd and Seeker Panel: sudo /usr/local/share/seekerd/uninstall.sh
# Each user's ~/.config/seekerd.conf is kept.
if [ "$(id -u)" != 0 ]; then
  echo "Run with sudo: sudo $0" >&2
  exit 1
fi
user=$(stat -f %Su /dev/console)
if [ -n "$user" ] && [ "$user" != root ]; then
  launchctl bootout "gui/$(id -u "$user")/com.loic.seekerd" 2>/dev/null || true
fi
rm -f /Library/LaunchAgents/com.loic.seekerd.plist /usr/local/bin/seekerd
rm -rf /usr/local/share/seekerd /Applications/SeekerPanel.app
pkgutil --forget com.loic.seekerd >/dev/null 2>&1 || true
echo "seekerd removed. Its entry in System Settings → Privacy & Security →"
echo "Accessibility can be deleted there with the \"−\" button."

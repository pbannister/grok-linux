#!/bin/sh
#
# site-state-fetch.sh: gather live state and write it as KEY=value lines to
# the site state file that scripts/site-build.sh substitutes into the pages.
#
# The state file is generated output and must not be edited by hand.
#
# This project captures git state plus a sanitized host summary used by
# site.in/dashboard.txt. Every host probe is optional and absent tools or paths
# render as "unavailable", so the pages still build on another host.
#
# Convention: a state fetch that reads hardware, systemctl, or the network
# MUST run on the owning host, not on the build host, so the value is measured
# where the service runs (for example `ssh <host> 'make state'`).
#
# Values are sanitized before they are written: $HOME becomes ~ and HTML is
# escaped, because the values land in HTML and the publish gate refuses
# absolute home paths.
#
# Usage: site-state-fetch.sh [OUTPUT_FILE]
# The default OUTPUT_FILE is dataflow.out/site-state.txt relative to the
# repository root.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)
OUTPUT_FILE=${1:-"$REPOSITORY_ROOT/dataflow.out/site-state.txt"}

# tidy: sanitize one value for publication (home path -> ~, HTML escaped).
tidy() {
    printf '%s' "$1" | sed "s|$HOME|~|g" | sed 's/&/\&amp;/g; s/</\&lt;/g; s/>/\&gt;/g'
}

# symbolic-ref (not rev-parse --abbrev-ref) so a detached HEAD reports
# "unknown" instead of the literal "HEAD".
state_fetched=$(tidy "$(date -Is 2>/dev/null || date)")
state_host=$(tidy "$(hostname 2>/dev/null || echo unknown)")
state_branch=$(tidy "$(git -C "$REPOSITORY_ROOT" symbolic-ref -q --short HEAD 2>/dev/null || echo unknown)")
state_commit=$(tidy "$(git -C "$REPOSITORY_ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)")

# Host summary facts (sanitized; every probe is optional so the build stays portable).
state_os_pretty=$(tidy "$(sed -n 's/^PRETTY_NAME=//p' /etc/os-release 2>/dev/null | tr -d '"' || true)")
[ -n "$state_os_pretty" ] || state_os_pretty=unavailable
state_kernel_release=$(tidy "$(uname -r 2>/dev/null || true)")
[ -n "$state_kernel_release" ] || state_kernel_release=unavailable
state_desktop_session=$(tidy "${XDG_CURRENT_DESKTOP:-${XDG_SESSION_TYPE:-}}")
[ -n "$state_desktop_session" ] || state_desktop_session=unavailable
state_gnome_shell=$(tidy "$(gnome-shell --version 2>/dev/null || true)")
[ -n "$state_gnome_shell" ] || state_gnome_shell=unavailable
state_root_usage=$(tidy "$(df -h / 2>/dev/null | awk 'NR == 2 { print $3 "/" $2 " (" $5 " used)" }')")
[ -n "$state_root_usage" ] || state_root_usage=unavailable

if command -v dpkg-query >/dev/null 2>&1; then
    state_dpkg_installed=$(dpkg-query -f '${db:Status-Abbrev} ${binary:Package}\n' -W 2>/dev/null \
        | awk '$1 ~ /^ii/ { n++ } END { print n + 0 }')
    state_apt_residual=$(dpkg-query -f '${db:Status-Abbrev} ${binary:Package}\n' -W 2>/dev/null \
        | awk '$1 ~ /^rc/ { n++ } END { print n + 0 }')
else
    state_dpkg_installed=unavailable
    state_apt_residual=unavailable
fi

if command -v apt-mark >/dev/null 2>&1; then
    state_apt_manual=$(apt-mark showmanual 2>/dev/null | wc -l | tr -d ' ')
else
    state_apt_manual=unavailable
fi

if command -v snap >/dev/null 2>&1; then
    state_snap_active=$(snap list 2>/dev/null | tail -n +2 | grep -c . || true)
    state_snap_disabled=$(snap list --all 2>/dev/null | grep -c 'disabled' || true)
else
    state_snap_active=unavailable
    state_snap_disabled=unavailable
fi

if [ -d "$HOME/Applications" ]; then
    state_appimage_active=$(find "$HOME/Applications" -maxdepth 1 -type f -name '*.AppImage' 2>/dev/null | wc -l | tr -d ' ')
    state_appimage_previous=$(find "$HOME/Applications" -maxdepth 1 -type f -name '*.previous' 2>/dev/null | wc -l | tr -d ' ')
else
    state_appimage_active=unavailable
    state_appimage_previous=unavailable
fi

if command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1; then
    state_docker_images=$(docker images -q 2>/dev/null | wc -l | tr -d ' ')
    state_docker_containers=$(docker ps -aq 2>/dev/null | wc -l | tr -d ' ')
else
    state_docker_images=unavailable
    state_docker_containers=unavailable
fi

if command -v incus >/dev/null 2>&1 && output_incus=$(incus list --format csv -c n 2>/dev/null); then
    state_incus_containers=$(printf '%s\n' "$output_incus" | sed '/^$/d' | wc -l | tr -d ' ')
else
    state_incus_containers=unavailable
fi

if [ -d "$HOME/.nvm/versions/node" ]; then
    state_nvm_versions=$(find "$HOME/.nvm/versions/node" -mindepth 1 -maxdepth 1 -type d 2>/dev/null | wc -l | tr -d ' ')
else
    state_nvm_versions=unavailable
fi

if [ -d "$HOME/.cache/huggingface/hub" ]; then
    state_hf_cache_size=$(tidy "$(du -sh "$HOME/.cache/huggingface/hub" 2>/dev/null | cut -f1)")
else
    state_hf_cache_size=unavailable
fi
[ -n "$state_hf_cache_size" ] || state_hf_cache_size=unavailable

mkdir -p "$(dirname "$OUTPUT_FILE")"

cat > "$OUTPUT_FILE" <<EOF
FETCHED=$state_fetched
HOST=$state_host
BRANCH=$state_branch
COMMIT=$state_commit
OS_PRETTY=$state_os_pretty
KERNEL_RELEASE=$state_kernel_release
DESKTOP_SESSION=$state_desktop_session
GNOME_SHELL=$state_gnome_shell
ROOT_USAGE=$state_root_usage
DPKG_INSTALLED=$state_dpkg_installed
APT_MANUAL=$state_apt_manual
APT_RESIDUAL=$state_apt_residual
SNAP_ACTIVE=$state_snap_active
SNAP_DISABLED=$state_snap_disabled
APPIMAGE_ACTIVE=$state_appimage_active
APPIMAGE_PREVIOUS=$state_appimage_previous
DOCKER_IMAGES=$state_docker_images
DOCKER_CONTAINERS=$state_docker_containers
INCUS_CONTAINERS=$state_incus_containers
NVM_VERSIONS=$state_nvm_versions
HF_CACHE_SIZE=$state_hf_cache_size
EOF

echo "site-state-fetch: wrote $OUTPUT_FILE"
exit 0

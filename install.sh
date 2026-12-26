#!/bin/sh
set -eu

REPO="KarnesTH/dzgen"

info() { printf '%s\n' "$1"; }
fail() { printf 'Error: %s\n' "$1" >&2; exit 1; }

check_system() {
    command -v curl >/dev/null 2>&1 || fail "curl is required."
    command -v apt-get >/dev/null 2>&1 || fail "The package needs Ubuntu 26.04 or newer. Build dzgen from source on other systems."
    [ "$(dpkg --print-architecture)" = "amd64" ] || fail "There is only a package for amd64."
    [ "$(id -u)" -eq 0 ] || command -v sudo >/dev/null 2>&1 || fail "sudo is required to install the package."
}

latest_tag() {
    curl -fsSL --proto '=https' "https://api.github.com/repos/${REPO}/releases/latest" |
        sed -n 's/.*"tag_name"[[:space:]]*:[[:space:]]*"\(v[0-9][A-Za-z0-9.-]*\)".*/\1/p' | head -n 1
}

as_root() {
    if [ "$(id -u)" -eq 0 ]; then "$@"; else sudo "$@"; fi
}

main() {
    check_system
    tag=$(latest_tag)
    [ -n "$tag" ] || fail "Failed to get the latest version."
    package="dzgen_${tag#v}_amd64.deb"
    url="https://github.com/${REPO}/releases/download/${tag}/${package}"

    tmp_dir=$(mktemp -d)
    trap 'rm -rf "$tmp_dir"' EXIT
    trap 'exit 1' INT TERM
    chmod 755 "$tmp_dir"

    info "Downloading dzgen ${tag} ..."
    curl -fsSL --proto '=https' "$url" -o "${tmp_dir}/${package}" || fail "Failed to download ${url}"
    curl -fsSL --proto '=https' "${url}.sha256" -o "${tmp_dir}/${package}.sha256" ||
        fail "No checksum published for this release."
    (cd "$tmp_dir" && sha256sum --check --status "${package}.sha256") ||
        fail "Checksum does not match, installation canceled."

    info "Installing dzgen ${tag} ..."
    as_root apt-get update || fail "Failed to update the package lists."
    as_root apt-get install -y "${tmp_dir}/${package}" || fail "Failed to install the package."

    info ""
    info "Done. Run 'dzgen --help' inside your DayZ server directory, or 'dzgen' for the desktop app."
    info "Uninstall with 'sudo apt remove dzgen'."
}

main "$@"
#!/bin/sh
# pi-fast: faster everyday commands for 64-bit Raspberry Pi (and other 64-bit ARM Linux).
#   install:  curl -fsSL https://arancool3000.github.io/pi-beats-intel/install.sh | sh
#   remove:   the same line ending in   | sh -s -- --remove
# Only for your own account: no admin rights, no system files, no speed or heat settings changed.
set -eu
BASE=${PI_FAST_URL:-https://arancool3000.github.io/pi-beats-intel/dist}
SUM=bbfce7035e86e90af1a5c4b83904663405a1db0ced0dc0e801217a0d284c3703
DIR=$HOME/.local/share/pi-fast; BIN=$HOME/.local/bin; MARK='# pi-fast'
RCS="$HOME/.profile $HOME/.bash_profile $HOME/.bashrc $HOME/.zshrc"; FISH=$HOME/.config/fish/conf.d/pi-fast.fish
say() { printf '%s\n' "$*"; }
die() { say "pi-fast: $*" >&2; exit 1; }
unlink_ours() { for c in fastbc fz khsum psearch; do [ -L "$BIN/$c" ] || continue; case "$(readlink "$BIN/$c")" in "$DIR"/*) rm -f "$BIN/$c";; esac; done; }
main() {
  if [ "${1:-}" = --remove ]; then
    unlink_ours; rm -rf "$DIR"; rm -f "$FISH"
    for f in $RCS; do if [ -f "$f" ] && grep -q "$MARK\$" "$f"; then t=$(mktemp); grep -v "$MARK\$" "$f" > "$t" || :; cat "$t" > "$f"; rm -f "$t"; fi; done
    say "pi-fast is removed."; return
  fi
  [ "$(uname -s)" = Linux ] || die "this is for Linux on a 64-bit Raspberry Pi."
  case "$(uname -m)" in aarch64|arm64) ;; armv*) die "this Pi runs a 32-bit kernel. Use a 64-bit system on a Pi 3, 4, 5, 400, 500 or Zero 2.";; *) die "these programs are for 64-bit ARM, not $(uname -m).";; esac
  for c in tar gzip sha256sum mktemp; do command -v $c >/dev/null 2>&1 || die "please install '$c' first."; done
  T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
  if command -v curl >/dev/null 2>&1; then curl -fsSL "$BASE/pi-fast.tar.gz" -o "$T/p.tgz" || die "the download failed."
  elif command -v wget >/dev/null 2>&1; then wget -qO "$T/p.tgz" "$BASE/pi-fast.tar.gz" || die "the download failed."
  else die "please install 'curl' or 'wget' first."; fi
  [ "$(sha256sum "$T/p.tgz" | cut -d' ' -f1)" = "$SUM" ] || die "the download is damaged or not the right one. Nothing was installed."
  gzip -dc "$T/p.tgz" | tar xf - -C "$T"
  [ "$(echo '2^100' | "$T/pi-fast/fastbc" 2>/dev/null)" = 1267650600228229401496703205376 ] || die "the programs do not run on this system. Nothing was installed."
  mkdir -p "$BIN" "$(dirname "$DIR")"; unlink_ours; rm -rf "$DIR"; mv "$T/pi-fast" "$DIR"; L=
  for c in fastbc fz khsum psearch; do
    if [ $c = khsum ] && ! grep -qw sha2 /proc/cpuinfo; then say "khsum left out: this chip has no SHA-256 circuits (a Pi 5, 500 or 500+ does)."; continue; fi
    if [ -e "$BIN/$c" ] || [ -L "$BIN/$c" ]; then say "$c left out: you already have another $BIN/$c."; continue; fi
    ln -s "$DIR/$c" "$BIN/$c"; L="$L $c"
  done
  case ":$PATH:" in *":$BIN:"*) ;; *)
    line='case ":$PATH:" in *":$HOME/.local/bin:"*) ;; *) PATH="$HOME/.local/bin:$PATH"; export PATH;; esac '$MARK
    for f in $RCS; do
      case $f in */.profile) ;; *) [ -f "$f" ] || continue;; esac
      grep -q "$MARK\$" "$f" 2>/dev/null || { [ ! -s "$f" ] || [ -z "$(tail -c1 "$f")" ] || echo >> "$f"; printf '%s\n' "$line" >> "$f"; }
    done
    if [ -d "$HOME/.config/fish" ]; then mkdir -p "$(dirname "$FISH")"; echo 'contains -- $HOME/.local/bin $PATH; or set -gx PATH $HOME/.local/bin $PATH' > "$FISH"; fi
    say "Open a new terminal (or log in again) so it finds the new commands.";;
  esac
  say "Installed:$L"; say ""
  say "  fastbc                  the bc calculator, up to 95 times faster on very long numbers"
  say "  fz zip OUT.zip FOLDER   zips with every core       fz unzip FILE.zip FOLDER"
  say "  psearch WORD FOLDER     finds a word in all files"
  case "$L" in *khsum*) say "  khsum FILES             SHA-256 checksums with every core";; esac
  say ""; say "Try it:  time echo 'scale=5000; 4*a(1)' | fastbc -l"
}
main "$@"

#!/usr/bin/env bash
# Build the logz PBOs on Linux with dayz-dev-tools (`pbo`); see AGENTS.md section 3.
# Output: build/@dzo_logz/addons/dzo_logz.pbo and dzo_logz_expansion.pbo (hooks for DayZ Expansion, inert
# without it) -- copy the @dzo_logz folder to the server as a servermod.
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# The PBO needs a "dzo_logz" prefix header with the files at the archive root (what AddonBuilder
# writes with -prefix=dzo_logz): config.cpp registers script modules as dzo_logz/scripts/3_game and the
# engine resolves them through the prefix. Without the header (files under a logz/ folder
# instead) the mod's config is read but NONE of its scripts load, silently.
out="$repo/build/@dzo_logz/addons/dzo_logz.pbo"
out_expansion="$repo/build/@dzo_logz/addons/dzo_logz_expansion.pbo"

mkdir -p "$(dirname "$out")"
rm -f "$out" "$out_expansion"
pbo -H prefix=dzo_logz "$out" -C "$repo" config.cpp scripts LICENSE 2>/dev/null
unpbo --list "$out" | tail -n 3
echo "Built $out"

# The Expansion hooks are a second addon: its CfgPatches requires Expansion's addons, which
# makes its modded classes compile after Expansion's. Without Expansion the server only warns
# ("requires addon") and the #ifdef'd scripts compile to nothing.
pbo -H prefix=dzo_logz_expansion "$out_expansion" -C "$repo/expansion" config.cpp scripts 2>/dev/null
unpbo --list "$out_expansion" | tail -n 3
echo "Built $out_expansion"

# Ship mod.cpp and sign with the dzo_logz key when it is present (secrets/ is git-ignored).
# Servermods need no signature on clients; the key is for servers with verifySignatures.
cp "$repo/mod.cpp" "$repo/build/@dzo_logz/mod.cpp"
key="$repo/secrets/dzo_logz.biprivatekey"
if [ -f "$key" ]; then
	mkdir -p "$repo/build/@dzo_logz/keys"
	cp "$repo/keys/dzo_logz.bikey" "$repo/build/@dzo_logz/keys/"
	for pbo_file in "$out" "$out_expansion"; do
		armake2 sign -f "$key" "$pbo_file"
	done
	echo "Signed with dzo_logz key"
fi

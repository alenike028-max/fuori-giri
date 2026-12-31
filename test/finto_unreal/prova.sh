#!/bin/sh
# Fa leggere i capitoli a un compilatore, con un Unreal finto:  sh test/finto_unreal/prova.sh [file.cpp ...]
# Senza argomenti legge tutti i *GameMode.cpp del gioco e le bozze in Unreal/Strumenti/da_fare. AVVISI=1 mostra anche gli avvisi.
QUI=$(cd "$(dirname "$0")" && pwd); GIOCO=$QUI/../../Unreal/Source/FuoriGiri; FARE=$QUI/../../Unreal/Strumenti/da_fare; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
[ $# -gt 0 ] || set -- "$GIOCO"/*GameMode.cpp $(find "$FARE" -name '*GameMode.cpp' 2>/dev/null)
mkdir "$T/gioco" "$T/unreal"
# Unreal scrive da solo "Super" in ogni classe: qui lo fa awk, sulla copia delle intestazioni.
for H in "$GIOCO"/*.h "$GIOCO"/*.inl $(find "$FARE" -name '*.h' 2>/dev/null); do
	awk '/^class .*FUORIGIRI_API .* : public /{ n=split($0,a," "); base=a[n] } /GENERATED_BODY\(\)/{ sub(/GENERATED_BODY\(\)/, "public: using Super = " base ";") } { print }' "$H" > "$T/gioco/$(basename "$H")"
done
cp "$@" "$T/gioco/"
# Ogni intestazione di Unreal diventa un rimando a FintoUnreal.h; quelle del gioco restano le vere.
cat "$T"/gioco/* | grep -oE '#include "[^"]+"' | cut -d'"' -f2 | sort -u | while read -r H; do
	[ -f "$T/gioco/$H" ] || { mkdir -p "$T/unreal/$(dirname "$H")"; echo '#include "FintoUnreal.h"' > "$T/unreal/$H"; }
done
# Piu file insieme, uno per processore; l'elenco esce comunque in ordine.
cat > "$T/leggi.sh" <<'FINE'
cd "$T/gioco" || exit 1
if ${CXX:-g++} -std=c++20 -fsyntax-only -Wall -Wshadow -Wno-unused -Wno-non-virtual-dtor -I"$QUI" -I"$T/unreal" "$1" 2> "$T/$1.esito"; then echo "OK      $1" > "$T/$1.dice"
else { echo "ERRORE  $1"; grep -E 'error:' "$T/$1.esito" | head -"${QUANTI:-12}"; } > "$T/$1.dice"; touch "$T/male"; fi
[ -z "$AVVISI" ] || grep 'warning:' "$T/$1.esito" | sort -u | head -20 >> "$T/$1.dice"
FINE
export T QUI CXX QUANTI AVVISI
for F in "$@"; do basename "$F"; done | xargs -P "$(nproc)" -I{} sh "$T/leggi.sh" {}
for F in "$@"; do cat "$T/$(basename "$F").dice"; done
[ ! -f "$T/male" ]

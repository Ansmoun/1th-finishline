# alfa_verif.sh - bateria de verificacion del area ALFA en un solo comando.
# Uso (desde la raiz del repo): RAYLIB_BASE=<ruta> sh tools/alfa_verif.sh
# Compila juego + harnesses, corre tests logicos, dialog_check, las capturas
# de duelo (4 pistas) y la hoja de contactos; exit no-cero al primer fallo.
set -eu

RAYLIB_BASE="${RAYLIB_BASE:?RAYLIB_BASE=<ruta de raylib>}"
export RAYLIB_PLATFORM="${RAYLIB_PLATFORM:-PLATFORM_MEMORY}"

echo "== build juego"
RAYLIB_BASE="$RAYLIB_BASE" bash build.sh >/dev/null
echo "== build harnesses"
RAYLIB_BASE="$RAYLIB_BASE" sh tools/build_harnesses.sh >/dev/null

echo "== tests logicos"
for t in save_test economy_test capitulos_test liga_test codigos_test data_check; do
    ./build/$t >/dev/null
    echo "ok $t"
done

echo "== dialog_check (escenas del guion H3)"
./build/dialog_check | tail -1

echo "== smoke headless 25 s (exit 124 esperado)"
timeout 25 ./build/1th-finishline >/dev/null 2>&1 && {
    echo "FALLO: el juego termino antes de 25 s"; exit 1; } || [ $? -eq 124 ]
echo "ok smoke"

echo "== autoplay 40 s (exit 124 esperado)"
timeout 40 env 1TH_AUTOPLAY=1 ./build/1th-finishline >/dev/null 2>&1 && {
    echo "FALLO: autoplay termino antes de 40 s"; exit 1; } || [ $? -eq 124 ]
echo "ok autoplay"

echo "== autoplay dialogo (cap5 con retratos lo6000)"
timeout 40 env 1TH_AUTOPLAY=1 1TH_AUTOPLAY_DIALOGO=1 ./build/1th-finishline > /tmp/alfa_verif_dlg.log 2>&1 \
    || [ $? -eq 124 ]
count=$(grep -c "AUTOPLAY: historia escena assets/dialogos/cap5.txt" /tmp/alfa_verif_dlg.log)
[ "$count" -eq 1 ] || { echo "FALLO: cap5 se cargo $count veces (esperado 1)"; exit 1; }
loads=$(grep -c "characters_opt.*lo6000.vrm] File loaded successfully" /tmp/alfa_verif_dlg.log)
[ "$loads" -ge 1 ] || { echo "FALLO: ningun retrato lo6000 cargo"; exit 1; }
echo "ok autoplay dialogo (cap5 x1, $loads retratos lo6000)"

echo "== autoplay historia (intro + cap1..cap5 encadenados)"
timeout 100 env 1TH_AUTOPLAY=1 1TH_AUTOPLAY_HISTORIA=1 ./build/1th-finishline > /tmp/alfa_verif_hist.log 2>&1 \
    || [ $? -eq 124 ]
scenes=$(grep -c "AUTOPLAY: historia escena" /tmp/alfa_verif_hist.log)
[ "$scenes" -eq 6 ] || { echo "FALLO: $scenes escenas de 6"; exit 1; }
echo "ok autoplay historia (6/6 escenas)"

echo "== rivales por pista (banner del reto, P6)"
mkdir -p /tmp/alfa_verif
for i in 0 1 2 3; do
    ./build/rival_snap /tmp/alfa_verif/rival_$i.png $i >/dev/null
    echo "ok pista $i"
done

echo "== hoja de contactos (P3/P4, un proceso por VRM)"
python3 tools/chars/portraits_sheet_regen.py /tmp/alfa_verif/contact_sheet.png

echo "== capturas UI (U13)"
./build/uisnap_extras /tmp/alfa_verif 1280 720 >/dev/null
./build/uisnap_dialogo 960 540 /tmp/alfa_verif/u13 >/dev/null

echo "TODO OK"

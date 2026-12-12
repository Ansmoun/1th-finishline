#!/bin/sh
# Compila los harnesses de verificacion (antes se hacian "a mano",
# deuda #3 del reporte 2026-12-05). Uso: tools/build_harnesses.sh
set -eu

RAYLIB_BASE="${RAYLIB_BASE:-/home/ansmoun/Descargas/raylib}"
if [ -f "$RAYLIB_BASE/src/raylib.h" ]; then
    RAYLIB_DIR="$RAYLIB_BASE"
else
    FOUND=$(find "$RAYLIB_BASE" -maxdepth 3 -name raylib.h -path '*/src/*' 2>/dev/null | head -n1 || true)
    if [ -z "$FOUND" ]; then
        echo "Error: no se encontro raylib.h bajo $RAYLIB_BASE" >&2
        exit 1
    fi
    RAYLIB_DIR=$(dirname "$(dirname "$FOUND")")
fi

SRCS=$(find src -maxdepth 1 -name '*.c' ! -name 'main.c' | sort)
LIB="$RAYLIB_DIR/src/libraylib.a"
RAYLIB_PLATFORM="${RAYLIB_PLATFORM:-PLATFORM_DESKTOP}"
if [ ! -f "$LIB" ]; then
    echo "Compilando raylib en $RAYLIB_DIR/src ..."
    ( cd "$RAYLIB_DIR/src" && make PLATFORM=$RAYLIB_PLATFORM -j"$(nproc)" )
fi

# PLATFORM_MEMORY (raylib software, sin ventana) no necesita GL ni X11.
if [ "$RAYLIB_PLATFORM" = "PLATFORM_MEMORY" ]; then
    SYS_LIBS="-lm -lpthread -ldl -lrt"
else
    SYS_LIBS="-lGL -lm -lpthread -ldl -lrt -lX11"
fi

mkdir -p build
build() {
    name=$1
    src=$2
    echo "== $name"
    gcc -Wall -Wextra -std=c99 -O2 \
        -I"$RAYLIB_DIR/src" -Iinclude -Itools/chars \
        "$src" $SRCS "$LIB" \
        -o "build/$name" \
        $SYS_LIBS \
        ${RAYLIB_EXTRA_LIBS:-}
}

# tests de logica (CI tambien los corre)
build save_test tools/save_test.c
build economy_test tools/economy_test.c
build world_test tools/world_test.c
build world_rail_qa tools/world_rail_qa.c
build world_compo_qa tools/world_compo_qa.c
build world_walktest tools/world_walktest.c
build tutorial_test tools/tutorial_test.c
build modos_test tools/modos_test.c
build select_setup_test tools/select_setup_test.c
build select_cards_test tools/select_cards_test.c
build vinyl_test tools/vinyl_test.c
build paint_test tools/paint_test.c
build garage_test tools/garage_test.c
build ui_test tools/ui_test.c
build input_test tools/input_test.c
build camera_test tools/camera_test.c
build hud_bob_test tools/hud_bob_test.c
build arranque_test tools/arranque_test.c
build ghost_fx_test tools/ghost_fx_test.c
build rival_h5_test tools/rival_h5_test.c
build stats_h7_test tools/stats_h7_test.c
build vinyl_perf_test tools/vinyl_perf_test.c
build colision_h7_test tools/colision_h7_test.c
build drift_fx_test tools/drift_fx_test.c
build danio_h8_test tools/danio_h8_test.c
build campeonato_test tools/campeonato_test.c
build cine_test tools/cine_test.c
build options_sec_test tools/options_sec_test.c
build faro_flare_qa tools/faro_flare_qa.c
build farola_flare_qa tools/farola_flare_qa.c
build garage_rines_qa tools/garage_rines_qa.c
build arranque_flota_test tools/arranque_flota_test.c
build uisnap_pause tools/uisnap_pause.c
build drift_test tools/drift_test.c
build ghost_test tools/ghost_test.c
build traffic_api_test tools/traffic_api_test.c
build portrait_test tools/portrait_test.c

# harnesses de render/verificacion
build wheeltest tools/cars/wheeltest.c
build spoiler_anclaje tools/cars/spoiler_anclaje.c
build rin_glb_probe tools/cars/rin_glb_probe.c
build rin_ab tools/rin_ab.c
build vinyl_snap tools/cars/vinyl_snap.c
build tuning_restore_test tools/cars/tuning_restore_test.c
build car_audit tools/cars/car_audit.c
build carsnap3 tools/cars/carsnap3.c
build anim_debug tools/chars/anim_debug.c
build vrm_metrics tools/chars/vrm_metrics.c
build vrm_bench tools/chars/vrm_bench.c
build uisnap_road tools/uisnap_road.c
build fontsnap tools/fontsnap.c
build rival_snap tools/rival_snap.c
build dialog_check tools/dialogs/dialog_check.c
build portraits_sheet tools/portraits_sheet.c

echo "Harnesses en build/"
build uisnap_options tools/uisnap_options.c
build uisnap_menu tools/uisnap_menu.c
build uisnap_multires tools/uisnap_multires.c
build uisnap_hud tools/uisnap_hud.c
build uisnap_dialogo tools/uisnap_dialogo.c
build uisnap_extras tools/uisnap_extras.c
build uisnap_garage tools/uisnap_garage.c
build uisnap_dialog tools/uisnap_dialog.c
build music_audit tools/music_audit.c
build music_loop_test tools/music_loop_test.c
build uisnap_select tools/uisnap_select.c
build branding_snap tools/branding_snap.c
build portrait_debug tools/portrait_debug.c
build vrt_probe tools/vrt_probe.c
build pt_calib tools/pt_calib.c
build codigos_test tools/codigos_test.c
build liga_test tools/liga_test.c
build worldprog_test tools/worldprog_test.c
build japon_test tools/japon_test.c
build capitulos_test tools/capitulos_test.c
build data_check tools/data_check.c
build track_len_probe tools/track_len_probe.c
build minimap_snap tools/minimap_snap.c
build minimap_align tools/minimap_align.c
build sectors_test tools/sectors_test.c
build sprint_meta_test tools/sprint_meta_test.c
build eventos_test tools/eventos_test.c
build duelo_test tools/duelo_test.c
build dialog_test tools/dialog_test.c
build options_test tools/options_test.c
build save_q2_test tools/save_q2_test.c

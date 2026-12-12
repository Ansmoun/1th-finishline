#!/usr/bin/env python3
"""Pipeline de coches del hito 1 (R34 GT-R y AE86 Trueno, Lexyc16).

Del GLB crudo de Sketchfab al GLB final del juego:
  1. import + bake de transforms (jerarquia Sketchfab -> espacio mundo)
  2. orientacion: morro +Y en Blender (glTF -Z, convencion del motor),
     escala a longitud real, origen a 0.45*altura sobre el suelo
     (regla de ModelSplitWheels: centro de rueda por debajo de 0.1*half.y)
  3. corte de ruedas fusionadas en la carroceria (R34) por cluster
     geometrico, con materiales wheel/tire separados
  4. clasificacion de materiales por nombre (contrato de model.c:
     carpaint/glass/interior/wheel/tire/brake/light/exterior)
  5. recolor blanco selectivo de la carroceria (patron evo9: V/AO
     intactos) con bake de AO para que el tinte del motor tenga textura
  6. decimado de interior/carroceria hasta presupuesto de tris
  7. export GLB con texturas empaquetadas

Uso (bpy headless):
  LD_LIBRARY_PATH=... blender-python car_pipeline.py \
      SRC.glb OUT.glb preset [--report RUTA.json]
Presets: r34, ae86. Todo verificado por sondas numericas; el veredicto
estetico es del admin (laminas aparte con modular_render).
"""
import json
import math
import os
import struct
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

# ---------------------------------------------------------------- presets

PRESETS = {
    # Nissan Skyline R34 GT-R — Lexyc16, uid ff8fb2251dfa4bb9979e7022c5a6666c
    # CC-BY. Cola en +Y al importar (pilotos rojos en Image_1): gira 180.
    "r34": {
        "yaw_deg": 180.0,
        "target_len": 4.60,
        "wheel_split": {
            "mesh": "Object_2",
            # centros medidos por sonda de histogramas (local pre-escala):
            # FR/FL delante (y<0), RR/RL detras; x = lado
            "cuts": [
                (1, -1, 0.699, -1.392, -0.214),
                (-1, -1, -0.690, -1.403, -0.216),
                (1, 1, 0.672, 1.591, -0.251),
                (-1, 1, -0.663, 1.600, -0.253),
            ],
            "r_cut": 0.338,
            "half_w": 0.138,
        },
        "decimate": {
            "Object_2": 0.75,        # carroceria (tras el corte)
            "Object_9": 0.50,
            "Object_11": 0.50,
            "Object_13": 0.50,
            "Object_14": 0.35,
            "Object_10": 0.60,
            "Object_12": 0.60,
        },
        "ao_bake": ["Object_2"],
        "mat_map": {
            "Object_2": ("carpaint_body", "white"),
            "Object_3": ("light_front_cover", None),
            "Object_4": ("light_tail", None),
            "Object_5": ("light_front", None),
            "Object_6": ("glass_windows", None),
            "Object_7": ("exterior_trim", None),
            "Object_8": ("exterior_detail", None),
            "Object_9": ("interior_shell", None),
            "Object_10": ("interior_panel", None),
            "Object_11": ("interior_dash", None),
            "Object_12": ("interior_top", None),
            "Object_13": ("interior_low", None),
            "Object_14": ("interior_seats", None),
            "Object_15": ("exterior_stripe", None),
            "Object_16": ("exterior_stripe_red", None),
        },
        "expect_tris": {"Object_2": 26320, "Object_14": 15744},
    },
    # Toyota Corolla AE86 Trueno — Lexyc16, uid fe02fba6302e450ea8424591493341ea
    # CC-BY. Morro en +Y al importar (pilotos rojos en -Y, sonda de UV).
    "ae86": {
        "yaw_deg": 0.0,
        "target_len": 4.20,
        "wheel_split": None,   # ruedas ya separadas por esquina
        "decimate": None,      # ~22k tris, bajo presupuesto
        "ao_bake": ["Object_4"],   # textura plana solo en paneles blancos; el bajo negro conserva color plano
        "mat_map": {
            "Object_4": ("carpaint_body_white", "white_keep_v"),
            "Object_5": ("carpaint_body", "white_keep_v"),
            "Object_6": ("light_front", None),
            "Object_7": ("light_tail", None),
            "Object_8": ("exterior_trim", None),
            "Object_9": ("glass_windows", None),
            "Object_10": ("exterior_detail", None),
            "Object_11": ("interior_shell", None),
            "Object_12": ("exterior_detail_rear", None),
            "Object_14": ("wheel_rim", None),
            "Object_15": ("tire", None),
            "Object_16": ("brake", None),
            "Object_18": ("wheel_rim", None),
            "Object_19": ("tire", None),
            "Object_20": ("brake", None),
            "Object_22": ("wheel_rim", None),
            "Object_23": ("tire", None),
            "Object_24": ("brake", None),
            "Object_26": ("wheel_rim", None),
            "Object_27": ("tire", None),
            "Object_28": ("brake", None),
            "Object_30": ("exterior_plate", None),
            "Object_31": ("exterior_plate_bg", None),
            "Object_33": ("exterior_plate", None),
            "Object_34": ("exterior_plate_bg", None),
            "Object_36": ("carpaint_body", None),  # comparte mat con Object_5
            "Object_38": ("carpaint_decal_white", "white_pure"),  # vinilo tofu fuera
            "Object_39": ("exterior_mirror", None),
        },
        "expect_tris": {"Object_5": 4471, "Object_14": 2254},
    },
    # Toyota GT86 Stock — Racing Carz U3D (jsa201022), uid
    # c4732cfe6f65408eb387668b7a36f768, CC-BY-4.0. 23.4k tris, ruedas ya
    # separadas por esquina (Whl_HD_* rim+tyre, Caliper_*), morro +Y
    # (aleron en -Y medido por sonda de bboxes).
    "gt86": {
        "yaw_deg": 0.0,
        "target_len": 4.24,
        "wheel_split": None,
        "decimate": None,      # 23.4k tris, bajo presupuesto de 40k
        "ao_bake": [
            "body__012815SSCR_bodycolor_0",
            "wing__012815SSCR_bodycolor_0",
        ],
        "mat_map": {
            "body__012815SSCR_bodycolor_0": ("carpaint_body", "white"),
            "wing__012815SSCR_bodycolor_0": ("carpaint_body", "white"),
            "body__012815SSCR_diffuse_0": ("exterior_detail", None),
            "body__012815SSCR_reflective_0": ("exterior_shiny", None),
            "body__012815SSCR_trims_0": ("exterior_trim", None),
            "body__012815SSCR_glass_0": ("glass_body", None),
            "body__012815SSCR_windows_0": ("glass_windows", None),
            "body__012815SSCR_brakelights_0": ("light_tail", None),
            "body__012815SSCR_mirror_0": ("exterior_mirror", None),
            "interior__012815SSCR_interior_0": ("interior_shell", None),
            "interior__012815SSCR_mirror_0": ("interior_mirror", None),
            "interior__012815SSCR_brakelights_0": ("light_trim", None),
            "steering_wheel__012815SSCR_interior_0": ("interior_dash", None),
            "Whl_HD_FL__012815SSCR_HD_wheelrim_0": ("wheel_rim", None),
            "Whl_HD_FR__012815SSCR_HD_wheelrim_0": ("wheel_rim", None),
            "Whl_HD_RL__012815SSCR_HD_wheelrim_0": ("wheel_rim", None),
            "Whl_HD_RR__012815SSCR_HD_wheelrim_0": ("wheel_rim", None),
            "Whl_HD_FL__012815SSCR_HD_wheeltyre_0": ("tire", None),
            "Whl_HD_FR__012815SSCR_HD_wheeltyre_0": ("tire", None),
            "Whl_HD_RL__012815SSCR_HD_wheeltyre_0": ("tire", None),
            "Whl_HD_RR__012815SSCR_HD_wheeltyre_0": ("tire", None),
            "Caliper_FL__012815SSCR_HD_wheeltyre_0": ("brake_caliper", None),
            "Caliper_FR__012815SSCR_HD_wheeltyre_0": ("brake_caliper", None),
            "Caliper_RL__012815SSCR_HD_wheeltyre_0": ("brake_caliper", None),
            "Caliper_RR__012815SSCR_HD_wheeltyre_0": ("brake_caliper", None),
        },
        "expect_tris": {"body__012815SSCR_bodycolor_0": 4570},
    },
    # Mazda RX-8 — rSquare, uid 6ad688c8f3c24d439d56cc24c62fdbea, CC-BY.
    # 9.05k tris, 5 mallas (carroceria + 4 ruedas ya separadas), UN material
    # "lambert2" compartido por las 5 (apply_mat_map lo unifica por malla).
    # Morro en +X por sonda UV/textura: luneta 100% cristal oscuro (V<0.25,
    # sat 0.03) en minX; capo rojo puro (sat 0.71) en maxX. yaw 90 -> morro +Y.
    # La liveria va pintada en la textura base 1024: recolor white_keep_v
    # (hue->blanco conservando V) deja cuerpo blanco y cristales oscuros.
    "rx8": {
        "yaw_deg": 90.0,
        "target_len": 4.425,
        "wheel_split": None,
        "decimate": None,      # 9.05k tris, muy bajo presupuesto de 40k
        "ao_bake": [],
        "strip_pbr": True,
        "force_opaque": [
            "polySurface2_lambert2_0",
            "polySurface27_lambert2_0",
            "polySurface28_lambert2_0",
            "polySurface29_lambert2_0",
            "polySurface30_lambert2_0",
        ],
        "mat_map": {
            "polySurface2_lambert2_0": ("carpaint_body", "white_lift_v"),
            "polySurface27_lambert2_0": ("wheel_rim_fl", None),
            "polySurface30_lambert2_0": ("wheel_rim_fr", None),
            "polySurface28_lambert2_0": ("wheel_rim_rl", None),
            "polySurface29_lambert2_0": ("wheel_rim_rr", None),
        },
        "expect_tris": {"polySurface2_lambert2_0": 5967},
    },
    # Lotus Elise Series 2 — ImperialBlue3D, uid
    # 963cb603918245b189717983c5036845, CC-BY. 4.97k tris, 5 mallas con
    # nombres claros (Body + FL/FR/RL/RR ya separadas, 990 tris por rueda),
    # UN material "Material.001" compartido + baseColor RGB 512 (metallic 0,
    # sin normal map, OPAQUE de fabrica). Morro en -Y: la sonda de centros de
    # ruedas da FL/FR en y=-0.77 y RL/RR en y=+0.78 -> yaw 180 -> morro +Y.
    "elise": {
        "yaw_deg": 180.0,
        "target_len": 3.72,
        "wheel_split": None,
        "decimate": None,      # 4.97k tris, muy bajo presupuesto
        "ao_bake": [],
        "strip_pbr": True,
        "force_opaque": [
            "Body_Material.001_0",
            "FL_Material.001_0",
            "FR_Material.001_0",
            "RL_Material.001_0",
            "RR_Material.001_0",
        ],
        "mat_map": {
            "Body_Material.001_0": ("carpaint_body", "white_lift_v"),
            "FL_Material.001_0": ("wheel_rim_fl", None),
            "FR_Material.001_0": ("wheel_rim_fr", None),
            "RL_Material.001_0": ("wheel_rim_rl", None),
            "RR_Material.001_0": ("wheel_rim_rr", None),
        },
        "expect_tris": {"Body_Material.001_0": 1008},
    },
    # Honda Integra Type R (DC2) 1998 — supercarmodels, uid
    # 8d01854cdd6d47a3961d6fc671582a3f, CC-BY. 16.2k tris, 6 mallas con
    # materiales semanticos (Body/Bonnet/Glass/wh(wheels)/Numberplate/
    # interior punch). Ruedas fusionadas en Object_7 (exactamente 4 cilindros
    # identicos, sonda: centros (±2.76, ±4.42, 0) en marco propio, r=1.037,
    # halfw=0.552) -> corte por cilindro como el r34. Morro en +Y (malla
    # Bonnet en y=24-26, por delante del body). Placa y interior traen RGBA
    # con alfa parcial (50%): binarizar post-export con glb_alpha_binarize
    # para no reventar la sonda CI de alfa parcial.
    "dc2": {
        "yaw_deg": 0.0,
        "target_len": 4.39,
        "wheel_split": {
            "mesh": "Object_7",
            "cuts": [
                (1, -1, 2.764, -4.423, 0.0),
                (-1, -1, -2.764, -4.419, 0.0),
                (1, 1, 2.757, 4.419, 0.0),
                (-1, 1, -2.757, 4.423, 0.0),
            ],
            "r_cut": 1.12,
            "half_w": 0.64,
        },
        "decimate": None,      # 16.2k tris, bajo presupuesto de 40k
        "ao_bake": [],
        "strip_pbr": True,
        "force_opaque": [
            "Object_6",
            "Object_2",
            "Object_7",
        ],
        "mat_map": {
            "Object_6": ("carpaint_body", "white_lift_v"),
            "Object_2": ("carpaint_bonnet", "white_lift_v"),
            "Object_3": ("glass_windows", None),
            "Object_4": ("exterior_detail", None),
            "Object_5": ("interior_shell", None),
            "Object_7": ("wheel_extra", None),
        },
        "expect_tris": {"Object_6": 9436},
    },
    # Acura RSX — SidewalkNZ, uid 58d53d51116347bd8f687204d808e92c, CC-BY.
    # 23.3k tris, 126 mallas y 41 materiales con nombres semanticos de
    # fabrica (Paint_Vivid_Blue_Pearl*, WINDSHIELD*, HEADLIGHT*,
    # BRAKELIGHT*, MAGSILVER rines, RUBBER neumaticos, ruedas ya separadas
    # por esquina). Morro en -Y por sonda de grupos: HEADLIGHT ctr_y=-1.52,
    # BRAKELIGHTGLASS ctr_y=+2.01 -> yaw 180. Paints con metallic 0.6 y
    # texturas de paleta diminutas (32x32) -> modo "white" + textura blanca
    # plana (ao_bake por nombre de material). DOORLINE/DECAL traen alfa
    # parcial (15.7k px): binarizar post-export con glb_alpha_binarize.
    "rsx": {
        "yaw_deg": 180.0,
        "target_len": 4.42,
        "wheel_split": None,
        "decimate": None,      # 23.3k tris, bajo presupuesto de 40k
        "ao_bake": ["carpaint_body"],
        "strip_pbr": True,
        "rules": [
            ("brakelightglass", "light_tail_glass", None),
            ("brakelight", "light_tail", None),
            ("headlight", "light_front", None),
            ("windshield", "glass_windows", None),
            ("windowmask", "glass_windows", None),
            ("paint_vivid_blue_pearl", "carpaint_body", "white"),
            ("interior", "interior_shell", None),
            ("magsilver", "wheel_rim", None),
            ("rubber", "tire", None),
            ("brakedisc", "brake_disc", None),
            ("caliper", "brake_caliper", None),
            ("engine", "interior_dash", None),
            ("doorline", "exterior_detail", None),
            ("decal", "exterior_detail", None),
            ("dullplastic", "exterior_detail", None),
            ("chassis", "exterior_chassis", None),
            ("plainnothing", "exterior_detail", None),
            ("chrome", "exterior_chrome", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "light_tail", "light_front", "wheel_rim",
            "tire", "brake_disc", "brake_caliper", "interior_shell",
            "interior_dash", "exterior_detail", "exterior_chassis",
            "exterior_chrome",
        ],
        "mat_map": {},
    },
    # FTO (niev, rip de juego con LODs): morro +Y, ruedas ya separadas en
    # 4 nodos padre, escala 1/100. UN solo material compartido gris; el
    # "material" real de cada pieza esta codificado en el NOMBRE de malla
    # ("_carPaint_080808FF", "_chrome", ...): reglas sobre malla + color.
    "fto": {
        "yaw_deg": 0.0,
        "target_len": 4.37,
        "wheel_split": None,
        "uniquify": True,
        "rules_on": "mesh",
        "drop_substr": ["_LOD", "blur_lip", "slod", "enginebay",
                        "engine_a", "undercarriage"],
        "decimate_rules": [
            ("carPaint", 0.10), ("wheel", 0.30),
            ("glass", 0.35), ("gls", 0.35),
            ("leather", 0.08), ("stitch", 0.08), ("plastic", 0.08),
            ("seatbelt", 0.08), ("dash", 0.10), ("gauge", 0.15),
            ("needles", 0.50), ("steering", 0.15),
            ("steel", 0.10), ("metal", 0.10), ("chrome", 0.12),
            ("rubber", 0.10), ("carbonfiber", 0.10),
            ("plateus", 0.40), ("wing", 0.40), ("mirror", 0.20),
        ],
        "ao_bake": ["carpaint_body"],
        "strip_pbr": True,
        "rules": [
            ("chmsl", "light_tail", (0.75, 0.12, 0.10)),
            ("taillight", "light_tail", (0.75, 0.12, 0.10)),
            ("headlight", "light_front", (0.95, 0.93, 0.85)),
            ("gls_lightbulb", "light_front", (0.98, 0.95, 0.80)),
            ("lights_smooth", "light_front", (0.95, 0.93, 0.85)),
            ("gls_colored", "light_front", (0.90, 0.60, 0.15)),
            ("gls_clear", "light_front", (0.90, 0.90, 0.85)),
            ("blackglass", "glass_windows", (0.04, 0.05, 0.07)),
            ("gls_windsheild", "glass_windows", (0.04, 0.05, 0.07)),
            ("gls_window", "glass_windows", (0.04, 0.05, 0.07)),
            ("glass", "glass_windows", (0.10, 0.11, 0.13)),
            ("carpaint", "carpaint_body", "white"),
            ("wheel", "wheel_rim", (0.55, 0.55, 0.58)),
            ("rotor", "brake_disc", (0.45, 0.45, 0.47)),
            ("caliper", "brake_caliper", (0.70, 0.10, 0.10)),
            ("needles", "interior_dash", (0.90, 0.15, 0.10)),
            ("gauge", "interior_dash", (0.10, 0.10, 0.11)),
            ("steering", "interior_dash", (0.12, 0.12, 0.13)),
            ("seatbelt", "interior_shell", (0.10, 0.10, 0.12)),
            ("leather", "interior_shell", (0.30, 0.25, 0.20)),
            ("stitch", "interior_shell", (0.25, 0.20, 0.16)),
            ("plastic", "interior_shell", (0.25, 0.25, 0.27)),
            ("dash", "interior_shell", (0.28, 0.28, 0.30)),
            ("interior", "interior_shell", (0.35, 0.35, 0.37)),
            ("backfacinggeo", "interior_shell", (0.42, 0.42, 0.44)),
            ("chrome", "exterior_chrome", (0.75, 0.76, 0.78)),
            ("carbonfiber", "exterior_detail", (0.12, 0.12, 0.14)),
            ("rubbertrim", "exterior_detail", (0.08, 0.08, 0.08)),
            ("rubber", "exterior_detail", (0.08, 0.08, 0.08)),
            ("steel", "exterior_detail", (0.55, 0.56, 0.58)),
            ("metal", "exterior_detail", (0.50, 0.50, 0.52)),
            ("grille", "exterior_detail", (0.05, 0.05, 0.05)),
            ("plateus", "exterior_detail", (0.85, 0.85, 0.85)),
            ("exhaust", "exterior_detail", (0.45, 0.45, 0.48)),
            ("wiper", "exterior_detail", (0.05, 0.05, 0.06)),
            ("wingmirror", "exterior_detail", (0.15, 0.15, 0.16)),
            ("mirror", "exterior_detail", (0.15, 0.15, 0.16)),
            ("material__", "interior_shell", (0.12, 0.12, 0.13)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "light_front", "light_tail", "wheel_rim",
            "brake_disc", "brake_caliper", "interior_shell",
            "interior_dash", "exterior_detail", "exterior_chrome",
        ],
        "mat_map": {},
    },
    # Nissan Silvia S13 K's (supercarmodels, uid 0b6b09fccbcb46f0875699b4e5f
    # ece3b, CC-BY): 8 mallas Object_N, 21.9k tris, mismo patron de autor que
    # el DC2. Morro +Y por sonda de luces (Punchaddlight rojo y<-6 = pilotos,
    # gris y>-6 = faros) -> yaw 0. Ruedas fusionadas en la malla Nissanps13
    # (4x1383 verts, SOLO ruedas): wheel_split por clusters medidos
    # (x=+-3.465, y=+-4.706, wz=0.022 del centro de malla, eje X lateral).
    # Pintura gris desaturada (mean 0.147, sat<0.25): white_lift_v no la
    # levanta -> blanco plano + ao_bake. Vidrio/alpha 58k px parciales ->
    # binarizar post-export con glb_alpha_binarize.py.
    "s13": {
        "yaw_deg": 0.0,
        "target_len": 4.52,
        "wheel_split": {
            "mesh": "Object_8",
            "mat_substr": "nissanps13",
            "cuts": [
                (1, 1, 3.465, 4.706, 0.022),
                (-1, 1, -3.465, 4.706, 0.022),
                (1, -1, 3.465, -4.706, 0.022),
                (-1, -1, -3.465, -4.706, 0.022),
            ],
            "r_cut": 1.45,
            "half_w": 0.70,
        },
        "decimate": None,      # 21.9k tris, bajo presupuesto de 40k
        "ao_bake": ["carpaint_body", "carpaint_bonnet"],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("bodyunref", "carpaint_body", "white"),
            ("bonnetunref", "carpaint_bonnet", "white"),
            ("glass1mtl", "glass_windows", None),
            ("punchalpha", "exterior_detail", None),
            ("punchaddlight", "light_front", None),
            ("nissanps13", "exterior_chassis", None),
        ],
        "force_opaque_targets": [],
        "mat_map": {},
    },
    # Nissan Silvia S15 Spec-R (supercarmodels, uid 86513ca79930451f8f73b101
    # 9451c583, CC-BY): 82 mallas Object_N, 80.8k tris, materiales semanticos
    # (Paint1/Wheel1/Tire1/BrakeDisc1/...). Bahia de motor completa visible
    # solo con capo abierto: drop_matsubstr (~6.5k tris). Ruedas fusionadas
    # en 3 mallas (Tire1/Wheel1/BrakeDisc1): splits multiples con prefijos
    # (los calipers quedan enteros: en la realidad no giran). Morro +Y
    # (Hot11 rojo y=-7.66 = pilotos; eje delantero y=+5.5). Paint1 amarillo
    # plano sin textura -> blanco tintable.
    "s15": {
        "yaw_deg": 0.0,
        "target_len": 4.445,
        # OJO: los Object_N de Blender no coinciden con los del glTF
        # (Object_79/80 de Blender son piezas de carroceria). Resolver SIEMPRE
        # por mat_substr (materiales originales Tire1/Wheel1/BrakeDisc1,
        # aun vivos en la fase de splits). Los calipers no se splitean.
        "wheel_split": None,
        "wheel_split_extra": [
            {"mesh": "", "mat_substr": "tire1", "prefix": "wtire",
             "rest_mat": "exterior_chassis",
             "cuts": [
                 (1, 1, 2.84, 4.83, 0.0), (-1, 1, -2.84, 4.83, 0.0),
                 (1, -1, 2.84, -4.87, 0.0), (-1, -1, -2.84, -4.87, 0.0)],
             "r_cut": 1.55, "half_w": 0.75},
            {"mesh": "", "mat_substr": "wheel1", "prefix": "wrim",
             "rest_mat": "exterior_chassis",
             "cuts": [
                 (1, 1, 2.84, 4.83, 0.0), (-1, 1, -2.84, 4.83, 0.0),
                 (1, -1, 2.84, -4.87, 0.0), (-1, -1, -2.84, -4.87, 0.0)],
             "r_cut": 1.55, "half_w": 0.75},
            {"mesh": "", "mat_substr": "brakedisc", "prefix": "wdisc",
             "rest_mat": "exterior_chassis",
             "cuts": [
                 (1, 1, 2.84, 4.83, 0.0), (-1, 1, -2.84, 4.83, 0.0),
                 (1, -1, 2.84, -4.87, 0.0), (-1, -1, -2.84, -4.87, 0.0)],
             "r_cut": 1.55, "half_w": 0.75},
        ],
        "drop_matsubstr": ["turbo", "intercooler", "radiator", "intake",
                           "filter", "fusebox", "heatshield", "sparkplug",
                           "oilfiller", "wastegate", "mishimoto",
                           "exhausthousing", "knhighflow"],
        # NOMBRES POST-RENAME: el plan se construye tras apply_mat_map,
        # asi que casa con los targets (carpaint_body...), no con los
        # originales (paint1 ya no existe en ese punto).
        "decimate_mat_rules": [
            ("carpaint_body", 0.50), ("wheel_rim", 0.50),
            ("interior_shell", 0.20), ("exterior_detail", 0.20),
            ("light_front", 0.30), ("light_tail", 0.30),
            ("exterior_chrome", 0.40), ("exterior_chassis", 0.20),
            ("interior_dash", 0.20),
        ],
        "ao_bake": ["carpaint_body"],
                "keep_tex": ["light", "hot", "ln3", "ln4", "glass", "window"],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("hot1", "light_tail", None),
            ("ln4", "light_tail", None),
            ("ln3", "light_front", None),
            ("tire1", "tire", (0.045, 0.045, 0.045)),
            ("wheel1", "wheel_rim", (0.30, 0.31, 0.33)),
            ("brakedisc", "brake_disc", (0.35, 0.35, 0.37)),
            ("brakecaliper", "brake_caliper", (0.22, 0.22, 0.24)),
            ("windows1", "glass_windows", None),
            ("paint", "carpaint_body", "white"),
            ("needle", "interior_dash", None),
            ("gaugecluster", "interior_dash", None),
            ("shiftknob", "interior_dash", None),
            ("seat", "interior_shell", None),
            ("floormats", "interior_shell", None),
            ("shiftboot", "interior_shell", None),
            ("rearspeakers", "interior_shell", None),
            ("interior1", "interior_shell", None),
            ("undercarriage", "exterior_chassis", None),
            ("frontsuspension", "exterior_chassis", None),
            ("rearcoilovers", "exterior_chassis", None),
            ("reardifferential", "exterior_chassis", None),
            ("frontswaybar", "exterior_chassis", None),
            ("chrome", "exterior_chrome", None),
            ("reflection", "exterior_chrome", None),
            ("line1", "exterior_detail", None),
            ("badge", "exterior_detail", None),
            ("boot", "exterior_detail", None),
            ("sidemirror", "exterior_detail", None),
            ("wipers", "exterior_detail", None),
            ("gasfiller", "exterior_detail", None),
            ("keyhole", "exterior_detail", None),
            ("seal", "exterior_detail", None),
            ("meshpart", "exterior_detail", None),
            ("grille", "exterior_detail", None),
            ("frontdress", "exterior_detail", None),
            ("intermediate", "exterior_detail", None),
            ("housings", "light_front", None),
            ("hoodsprayers", "exterior_detail", None),
            ("twinexit", "exterior_detail", None),
            ("idk", "exterior_detail", None),
            ("part", "exterior_detail", None),
            ("texture", "exterior_detail", None),
            ("trim", "exterior_detail", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "light_front", "light_tail", "wheel_rim",
            "tire", "brake_disc", "brake_caliper", "interior_shell",
            "interior_dash", "exterior_detail", "exterior_chrome",
            "exterior_chassis",
        ],
        "mat_map": {
            "wtire_0": ("tire", None), "wtire_1": ("tire", None),
            "wtire_2": ("tire", None), "wtire_3": ("tire", None),
            "wrim_0": ("wheel_rim", None), "wrim_1": ("wheel_rim", None),
            "wrim_2": ("wheel_rim", None), "wrim_3": ("wheel_rim", None),
            "wdisc_0": ("brake_disc", None), "wdisc_1": ("brake_disc", None),
            "wdisc_2": ("brake_disc", None), "wdisc_3": ("brake_disc", None),
        },
    },
    # Honda Beat PP1 (supercarmodels, uid 66e802c0bf7c4bda8fc3bc177fcc5ccb,
    # CC-BY): 64 mallas, 989k tris, SIN texturas (factores planos). Longitud
    # en Z crudo (tras import glTF->Blender queda en Y, assert de
    # oriented_frame OK). Ruedas YA separadas por esquina (Object_110..116,
    # 4x48k tris) con rin ("material" gris 0.678) y tire (negro) como
    # PRIMITIVAS de la misma malla: renombre por SLOT (rules_per_slot) con
    # reglas identidad para los datablocks compartidos. carpaint naranja
    # (1.0,0.72,0) -> blanco tintable + ao_bake. Decimado agresivo: 989k ->
    # <=40k (presupuesto Celeron).
    "beat": {
        "yaw_deg": 0.0,
        "target_len": 3.295,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_per_slot": True,
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("carpaint", "carpaint_body", "white"),
            ("material", "wheel_rim", None),
            ("wheel_rim", "wheel_rim", None),
            ("tire", "tire", None),
            ("brakedisk", "brake_disc", None),
            ("redglass", "light_tail", None),
            ("orangeglass", "exterior_detail", (0.90, 0.38, 0.05)),
            ("clearglass", "glass_windows", None),
            ("windowglass", "glass_windows", None),
            ("black", "exterior_chassis", None),
            ("chrome", "exterior_chrome", None),
            ("mirror", "exterior_chrome", None),
            ("interior_second", "interior_shell", None),
            ("mattemetal", "exterior_detail", None),
            ("material__", "exterior_detail", (0.30, 0.30, 0.32)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "light_tail", "exterior_detail", "exterior_chrome",
            "exterior_chassis", "interior_shell",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.035), ("wheel_rim", 0.05),
            ("glass_windows", 0.015), ("exterior_chassis", 0.035),
            ("exterior_chrome", 0.025), ("interior_shell", 0.035),
            ("light_tail", 0.05), ("exterior_detail", 0.08),
            ("brake_disc", 0.30), ("tire", 0.10),
        ],
    },
    # Suzuki Alto Works 2017 (supercarmodels, uid 0fda9e9048524ddba8f13e64de
    # 958f70, CC-BY): 13 mallas, 20.6k tris, materiales semanticos xxx1Mtl.
    # Sin material de pintura: el cuerpo es "RbumpChrome1Mtl" (gris 0.37
    # plano, la malla mayor) -> blanco tintable + ao_bake. Ruedas fusionadas
    # en 2 mallas (Rims1/Tyres1) con clusters PERFECTAMENTE simetricos
    # (1490x4 / 362x4 verts, r95 0.75/1.09 en las 4 esquinas), a diferencia
    # del Alto de EddyNL (descartado). Sin materiales de luz: faros/pilotos
    # van por el sistema de flares del juego. 20.6k < 40k: sin decimado.
    "alto2": {
        "yaw_deg": 0.0,
        "target_len": 3.395,
        "wheel_split": None,
        "wheel_split_extra": [
            {"mesh": "", "mat_substr": "tyres1", "prefix": "wtire",
             "rest_mat": "exterior_detail",
             "cuts": [
                 (1, 1, 2.43, 4.735, 0.0), (-1, 1, -2.43, 4.735, 0.0),
                 (1, -1, 2.43, -4.745, 0.0), (-1, -1, -2.43, -4.745, 0.0)],
             "r_cut": 1.25, "half_w": 0.55},
            {"mesh": "", "mat_substr": "rims1", "prefix": "wrim",
             "rest_mat": "exterior_detail",
             "cuts": [
                 (1, 1, 2.64, 4.74, 0.0), (-1, 1, -2.64, 4.74, 0.0),
                 (1, -1, 2.64, -4.74, 0.0), (-1, -1, -2.64, -4.74, 0.0)],
             "r_cut": 0.85, "half_w": 0.55},
        ],
        "ao_bake": ["carpaint_body"],
        "keep_tex": ["glass", "window", "interior", "dash", "rim", "tyre"],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("rbumpchrome", "carpaint_body", "white"),
            ("rbumptrim", "exterior_detail", None),
            ("rbumpmisc", "exterior_detail", (0.18, 0.18, 0.19)),
            ("badges", "exterior_detail", (0.18, 0.18, 0.19)),
            ("frontbadge", "exterior_detail", (0.18, 0.18, 0.19)),
            ("rearplate", "exterior_detail", (0.75, 0.74, 0.70)),
            ("sideskirt", "exterior_detail", None),
            ("chrome", "exterior_chrome", None),
            ("interior", "interior_shell", None),
            ("dash", "interior_dash", None),
            ("rims", "wheel_rim", None),
            ("tyres", "tire", None),
            ("rlglass", "glass_windows", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_detail",
            "exterior_chrome", "interior_shell", "interior_dash",
        ],
        "mat_map": {},
    },
    # Suzuki Alto Works stylized (EddyNL, uid 467f2e28ff334919879841216766903b,
    # CC-BY) — DESCARTADO por el criterio de ruedas: Rims/Tires son mallas
    # unicas de 4 esquinas con geometria asimetrica (FL x=-12.5 vs FR x=+15.4,
    # RL x=-21.1 vs RR x=+5.7, cluster RR contaminado rmax=12.3): sin split
    # fiable, wheelCount=0 en ModelSplitWheels y wheeltest en rojo. Preset
    # queda como registro del intento (lamina ia-read/lamina_hito5h_alto.png).
    # Morro +Z
    # (Head_light ctr z=57.4, Tail_light_red z=3.4) -> yaw 180. Ruedas como
    # mallas unicas por 4 esquinas (Rims/Tires/Brake_caliper): rename-only.
    # Body ya es blanco (tex mean 0.96): white + ao_bake para ApplyTint.
    "alto": {
        "yaw_deg": 180.0,
        "target_len": 3.295,
        "wheel_split": None,
        "decimate": None,      # 6245 tris, bajo presupuesto de 40k
        "ao_bake": ["carpaint_body"],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("tail_light", "light_tail", None),
            ("rear_orange", "light_tail", None),
            ("rear_white", "light_tail", None),
            ("head_light", "light_front", None),
            ("body_kit", "exterior_detail", None),
            ("black_window_trim", "exterior_detail", None),
            ("black_mat", "exterior_detail", None),
            ("brake_caliper", "brake_caliper", None),
            ("rims", "wheel_rim", None),
            ("tires", "tire", None),
            ("windows", "glass_windows", None),
            ("body", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [],
        "mat_map": {},
    },
    # Nissan 200SX Silvia S14 (Lexyc16, uid f2a917a924734a89a020e7f970e55e7c,
    # CC-BY): 32 mallas / 18229 tris, materiales genericos Material.0NN
    # clasificados por sonda de color+bbox. Ruedas YA separadas: 3 piezas x 4
    # esquinas (tire .021 d0.445, rin cara .022 t769, disco/buje .015 t28,
    # plano). Cola en +Y (pilotos rojos .010 / naranja .011 en y=+0.49) ->
    # yaw 180 (patron r34). Cristal .007 (alpha 0.25) y luneta .006 (alpha
    # 0.97). Cuerpo .003 gris 0.695 -> white + ao_bake. Housings .002 negros
    # en ambos extremos (faros van por flares, patron alto2). 18.2k < 40k:
    # sin decimado.
    "s14lx": {
        "yaw_deg": 180.0,
        "target_len": 4.52,
        "wheel_split": None,
        "wheel_split_extra": [],
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            (".003", "carpaint_body", "white"),
            (".021", "tire", (0.045, 0.045, 0.045)),
            (".022", "wheel_rim", (0.30, 0.31, 0.33)),
            (".015", "exterior_chassis", None),
            (".007", "glass_windows", None),
            (".006", "glass_windows", None),
            (".004", "exterior_chassis", None),
            (".005", "exterior_chassis", None),
            (".002", "exterior_chassis", None),
            (".020", "light_front", (0.85, 0.85, 0.85)),
            (".010", "light_tail", (0.80, 0.05, 0.05)),
            (".011", "light_tail", (0.90, 0.38, 0.05)),
            (".009", "interior_shell", (0.25, 0.25, 0.27)),
            (".008", "exterior_detail", (0.20, 0.20, 0.21)),
            (".012", "exterior_detail", (0.16, 0.16, 0.17)),
            (".026", "exterior_detail", (0.15, 0.15, 0.16)),
            (".017", "exterior_chrome", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_detail",
            "exterior_chassis", "light_front", "light_tail",
            "interior_shell", "exterior_chrome",
        ],
        "mat_map": {},
    },
    # Mazda RX-7 FC3S (Lexyc16, uid 8ac0df459f514950ab83ac37109a06ab, CC-BY):
    # 22 mallas / 40928 tris. Ruedas YA separadas (rin cara .005 t1345 +
    # neumatico .006 t572 x 4 esquinas). Morro +Y (parabrisas .015 alpha
    # 0.42 texturizado en y=+2.03), pilotos en -Y (.012/.013/.014). Plano
    # de sombra gigante (Object_22, Material.010, 2 tris) fuera via
    # drop_matsubstr. Cuerpo "Material" plano azulado COMPARTIDO con el
    # aleron (Object_13): catch-all final -> carpaint_body white. Cascaron
    # negro interior .001 y textura interior .011 (keep_tex). Decimado
    # ligero 40928 -> ~38k (presupuesto 40k).
    "fc": {
        "yaw_deg": 0.0,
        "target_len": 4.31,
        "wheel_split": None,
        "wheel_split_extra": [],
        "drop_matsubstr": [".010"],
        "ao_bake": ["carpaint_body"],
        "keep_tex": ["glass", "interior"],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            (".005", "wheel_rim", (0.25, 0.26, 0.28)),
            (".006", "tire", (0.045, 0.045, 0.045)),
            (".013", "light_tail", None),
            (".012", "light_tail", None),
            (".014", "light_tail", (0.75, 0.76, 0.78)),
            (".015", "glass_windows", None),
            (".002", "glass_windows", None),
            (".021", "exterior_chassis", None),
            (".004", "exterior_chassis", None),
            (".011", "interior_shell", None),
            (".001", "interior_shell", None),
            ("material", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_chassis",
            "interior_shell", "light_tail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("interior_shell", 0.70), ("exterior_chassis", 0.85),
            ("glass_windows", 0.80), ("light_tail", 0.80),
        ],
    },
    # Mazda MX-5 NA (Lexyc16, uid d51fcd44b74f4daf8012c41e0400c041, CC-BY):
    # 24 mallas / 51316 tris, nombres estilo Blender "Cube.NNN_Material.NNN_0"
    # (el material va DENTRO del nombre de malla) -> rules_on "mesh". Cola
    # en -Y (barra roja Cube.007_Material.002 y housing .001 en y=-201) ->
    # yaw 0. Cuerpo rojo Material.002 COMPARTIDO con la barra del piloto:
    # regla cube.007 antes que la general (primera coincidencia gana).
    # Ruedas ya separadas x3 piezas (tire .014 d45.8, rin .015 d34.9, buje
    # .017 plano). Plano vertical parasito (Plane_Material.005_0) fuera via
    # drop_substr "plane" (sin tocar el underbody Cube.001_Material.005_0).
    # Cristal .010/.004 (alpha ~0.83). Cubierta de pop-ups .013 blanca ->
    # carpaint_body. Decimado 51.3k -> <=40k.
    "mx5": {
        "yaw_deg": 0.0,
        "target_len": 3.97,
        "wheel_split": None,
        "wheel_split_extra": [],
        "drop_substr": ["Plane_Material"],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("cube.007_material.002", "light_tail", (0.80, 0.05, 0.05)),
            ("cube.007_material.001", "light_tail", (0.15, 0.15, 0.16)),
            ("cube.007_material.008", "light_tail", (0.90, 0.38, 0.05)),
            ("cube.007_material.009", "light_tail", (0.90, 0.38, 0.05)),
            ("material.014", "tire", (0.045, 0.045, 0.045)),
            ("material.015", "wheel_rim", (0.25, 0.26, 0.28)),
            ("material.017", "wheel_rim", (0.12, 0.12, 0.13)),
            ("material.010", "glass_windows", None),
            ("material.004", "glass_windows", None),
            ("material.012", "exterior_detail", (0.20, 0.20, 0.21)),
            ("material.013", "carpaint_body", "white"),
            ("material.001", "interior_shell", None),
            ("material.005", "exterior_chassis", None),
            ("material.002", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_detail",
            "exterior_chassis", "interior_shell", "light_tail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.75), ("interior_shell", 0.60),
            ("exterior_detail", 0.60), ("exterior_chassis", 0.70),
            ("glass_windows", 0.80), ("wheel_rim", 0.70), ("tire", 0.75),
        ],
    },
    # Honda NSX 1990 (Lexyc16, uid 1cc15628a00a4739a6b6c01128927c8d, CC-BY):
    # 38 mallas / 100362 tris (rines de 10679 tris x4). Decimado agresivo
    # 100k -> <=40k. Ruedas ya separadas x4 piezas (rin .023 d0.46, disco
    # interior .021 d0.354, buje .018, tire .011 texturizado d0.56). Morro
    # +Y (conjunto de faros .017 en y=+0.415, matriculas .016 en ambos
    # extremos), pilotos en -Y (.008/.013/.002/.007/.014). Cuerpo blanco
    # .003 (0.921) -> white + ao_bake. Cristal .004 alpha 0.78.
    "nsx": {
        "yaw_deg": 0.0,
        "target_len": 4.40,
        "wheel_split": None,
        "wheel_split_extra": [],
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            (".023", "wheel_rim", (0.30, 0.31, 0.33)),
            (".021", "brake_disc", (0.35, 0.35, 0.37)),
            (".018", "wheel_rim", (0.12, 0.12, 0.13)),
            (".011", "tire", (0.045, 0.045, 0.045)),
            (".003", "carpaint_body", "white"),
            (".004", "glass_windows", None),
            (".007", "light_tail", None),
            (".008", "light_tail", (0.75, 0.76, 0.78)),
            (".013", "light_tail", None),
            (".002", "light_tail", None),
            (".014", "light_tail", None),
            (".017", "light_front", (0.85, 0.85, 0.85)),
            (".016", "exterior_detail", (0.75, 0.74, 0.70)),
            (".009", "exterior_detail", (0.12, 0.12, 0.13)),
            (".012", "interior_dash", None),
            (".001", "exterior_detail", None),
            ("material_0", "exterior_chassis", None),
            (".005", "exterior_chassis", None),
            (".006", "exterior_chassis", None),
            (".010", "exterior_chassis", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "exterior_detail", "exterior_chassis", "interior_dash",
            "light_front", "light_tail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.42), ("wheel_rim", 0.26), ("tire", 0.75),
            ("brake_disc", 0.40), ("exterior_chassis", 0.45),
            ("exterior_detail", 0.50), ("glass_windows", 0.60),
            ("light_tail", 0.60), ("light_front", 0.50),
            ("interior_dash", 0.50),
        ],
    },
    # Porsche 911 (930) Turbo 1975 (Lexyc16, uid de1ffd344c41481892511f7fd332c136,
    # CC-BY): 32 mallas / 61218 tris. Ruedas ya separadas x3 piezas (tire
    # .008 d0.503, rin .002 d0.283 COMPARTIDO con trim negro, disco .005).
    # Cola en +Y (piloto rojo .006 y=+1.48) -> yaw 180 (patron r34/S14);
    # indicador naranja .010 y lentes blancas .013 en el morro -Y.
    # rules_on "mesh" (rin compartiendo material con trim): nombres de dos
    # digitos ANTES que object_4 (sustrito). Decimado 61k -> <=40k.
    "p930": {
        "yaw_deg": 180.0,
        "target_len": 4.29,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("object_30", "tire", (0.045, 0.045, 0.045)),
            ("object_34", "tire", (0.045, 0.045, 0.045)),
            ("object_38", "tire", (0.045, 0.045, 0.045)),
            ("object_44", "tire", (0.045, 0.045, 0.045)),
            ("object_28", "wheel_rim", (0.30, 0.31, 0.33)),
            ("object_32", "wheel_rim", (0.30, 0.31, 0.33)),
            ("object_36", "wheel_rim", (0.30, 0.31, 0.33)),
            ("object_42", "wheel_rim", (0.30, 0.31, 0.33)),
            ("object_29", "brake_disc", (0.35, 0.35, 0.37)),
            ("object_33", "brake_disc", (0.35, 0.35, 0.37)),
            ("object_37", "brake_disc", (0.35, 0.35, 0.37)),
            ("object_43", "brake_disc", (0.35, 0.35, 0.37)),
            ("object_40", "exterior_chassis", None),
            ("object_46", "exterior_chassis", None),
            ("object_24", "exterior_chassis", None),
            ("object_22", "exterior_chassis", None),
            ("object_26", "exterior_chassis", None),
            ("object_20", "exterior_chassis", None),
            ("object_16", "light_front", (0.90, 0.38, 0.05)),
            ("object_17", "light_front", (0.85, 0.85, 0.85)),
            ("object_6", "light_front", (0.85, 0.85, 0.85)),
            ("object_12", "light_tail", (0.75, 0.76, 0.78)),
            ("object_13", "light_tail", (0.85, 0.85, 0.85)),
            ("object_11", "light_tail", (0.80, 0.05, 0.05)),
            ("object_18", "glass_windows", None),
            ("object_14", "interior_shell", None),
            ("object_10", "exterior_detail", (0.20, 0.20, 0.21)),
            ("object_5", "exterior_chassis", None),
            ("object_8", "carpaint_body", "white"),
            ("object_9", "exterior_chassis", None),
            ("object_15", "exterior_chassis", None),
            ("object_4", "exterior_chassis", None),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "exterior_chassis", "light_front", "light_tail",
            "interior_shell", "exterior_detail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.60), ("wheel_rim", 0.50), ("tire", 0.70),
            ("exterior_chassis", 0.60), ("interior_shell", 0.70),
            ("glass_windows", 0.80), ("light_front", 0.80),
            ("light_tail", 0.80), ("exterior_detail", 0.70),
        ],
    },
    # Mitsubishi Lancer Evolution IX (heynic/vecarz, uid
    # c2b6b2d2cb384b2581913eda244de796, CC-BY): 226 mallas / 30469 tris,
    # materiales semanticos (Car_Body_Paint x107, Tyre_Wall/Tyre_Tread x4,
    # Wheel x6, Discs x4, Suspension x12, Lights_*). Ruedas ya separadas por
    # esquina: rin Wheel-material.002..005 d0.42 en x=+-0.774; los otros dos
    # Wheel son los RETROVISORES (d0.06, z=0.99) y comparten material ->
    # reglas exactas de rin primero, generica para espejos despues (primera
    # coincidencia gana). Morro en +Y (Lights_Satin y=+2.07 vs pilotos
    # y=-1.89) -> yaw 0. Lentes traseras .002/.003 y Pods .006-.009 ANTES de
    # la regla generica (sustrito). Sin decimado: 30.5k < 40k.
    "evo9h": {
        "yaw_deg": 0.0,
        "target_len": 4.49,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("Wheel-material.002", "wheel_rim", (0.55, 0.55, 0.58)),
            ("Wheel-material.003", "wheel_rim", (0.55, 0.55, 0.58)),
            ("Wheel-material.004", "wheel_rim", (0.55, 0.55, 0.58)),
            ("Wheel-material.005", "wheel_rim", (0.55, 0.55, 0.58)),
            ("Tyre_Wall", "tire", (0.09, 0.09, 0.09)),
            ("Tyre_Tread", "tire", (0.05, 0.05, 0.05)),
            ("Discs", "brake_disc", (0.35, 0.35, 0.37)),
            ("Lights_Satin-material.002", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Satin-material.003", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Satin-material", "light_front", (0.85, 0.85, 0.85)),
            ("Lights_Pod-material.006", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Pod-material.007", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Pod-material.008", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Pod-material.009", "light_tail", (0.70, 0.08, 0.05)),
            ("Lights_Pod-material", "light_front", (0.85, 0.85, 0.85)),
            ("Lights_Glass", "light_tail", (0.80, 0.80, 0.82)),
            ("glass", "glass_windows", None),
            ("Cabin", "interior_shell", None),
            ("Car_Body_Paint", "carpaint_body", "white"),
            ("Wheel-material", "exterior_detail", (0.75, 0.75, 0.77)),
            ("Suspension", "exterior_detail", (0.10, 0.10, 0.11)),
            ("Shiny_Metal", "exterior_detail", (0.72, 0.73, 0.75)),
            ("Grills", "exterior_detail", (0.08, 0.08, 0.09)),
            ("Matt", "exterior_detail", (0.12, 0.12, 0.13)),
            ("Mud_Flaps", "tire", (0.06, 0.06, 0.06)),
            ("Aerials", "exterior_detail", (0.30, 0.30, 0.32)),
            ("0130_Gainsboro", "exterior_detail", (0.45, 0.45, 0.47)),
            ("Material", "exterior_detail", (0.45, 0.45, 0.47)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "light_front", "light_tail", "interior_shell",
            "exterior_detail",
        ],
        "mat_map": {},
    },
    # Mitsubishi Lancer Evolution 6 (heynic/www.vecarz.com, uid
    # c3d5dcd8ff724bc88c46760d92fc5188, CC-BY): 99 mallas / 80904 tris a
    # escala ~1/120 (oriented_frame normaliza). Ruedas ya separadas por
    # esquina (WHEEL_mm_wheel_wheel 1798 tris x4, TYRE_mm_tyre_tire 504 x4,
    # disk x4, calipers misc); 9 mallas SIN prefijo son las del lado opuesto
    # (nombres reutilizados). Morro en -Y (HEADLIGHT_LENS y=-0.0195 vs
    # TAILLIGHT_LENS y=+0.0207) -> yaw 180 (patron r34/S14). Cuerpo =
    # material (23.5k, 12 mallas): reglas material_7/material_19 ANTES de la
    # generica (sustrito). Interior int1+mat0N. Decimado 80.9k -> <=40k.
    "evo6h": {
        "yaw_deg": 180.0,
        "target_len": 4.36,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("HEADLIGHT_LENS", "light_front", (0.85, 0.85, 0.85)),
            ("TAILLIGHT_LENS", "light_tail", (0.70, 0.08, 0.05)),
            ("BOOT_mm_lights", "light_tail", (0.70, 0.08, 0.05)),
            ("BRAKES", "light_tail", (0.70, 0.08, 0.05)),
            ("CHASSIS_mm_lights", "light_tail", (0.80, 0.80, 0.82)),
            ("lights", "light_front", (0.85, 0.85, 0.85)),
            ("wheel_wheel", "wheel_rim", (0.52, 0.52, 0.55)),
            ("wheel1_wheel", "wheel_rim", (0.52, 0.52, 0.55)),
            ("wheel2_wheel", "wheel_rim", (0.52, 0.52, 0.55)),
            ("tyre_tire", "tire", (0.06, 0.06, 0.06)),
            ("tyre1_tire", "tire", (0.06, 0.06, 0.06)),
            ("tyre2_tire", "tire", (0.06, 0.06, 0.06)),
            ("_mm_ext_ext", "carpaint_body", "white"),
            ("disk", "brake_disc", (0.35, 0.35, 0.37)),
            ("windows", "glass_windows", None),
            ("glass_surr", "exterior_detail", (0.05, 0.05, 0.06)),
            ("_mm_sw_sw", "interior_shell", None),
            ("_mm_cab_cab", "exterior_detail", (0.45, 0.45, 0.47)),
            ("mat0", "interior_shell", None),
            ("int1", "interior_shell", None),
            ("misc", "exterior_detail", (0.12, 0.12, 0.13)),
            ("phong1", "exterior_detail", (0.45, 0.45, 0.47)),
            ("standardSurface1", "exterior_detail", (0.10, 0.10, 0.11)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "light_front", "light_tail", "interior_shell",
            "exterior_detail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.30), ("interior_shell", 0.32),
            ("wheel_rim", 0.45), ("tire", 0.70), ("brake_disc", 0.80),
            ("exterior_detail", 0.45), ("light_front", 0.55),
            ("light_tail", 0.55), ("glass_windows", 0.80),
        ],
    },
    # Honda S2000 (JUSTGAME, uid 35b2e59eddd24c74a9544db7d789a13c, CC-BY):
    # 341 mallas / 25565 tris SIN decimar. Ruedas ya separadas con pivots
    # nombrados (wheel{FL,FR,BL,BR}_pivot_tyres Material.001 negro,
    # wheel.._pivot_Chrome Material.002, bone_caliper_.._pivot_details x4).
    # Morro en -Y (FL y=-1.208 vs BL y=+1.199) -> yaw 180. Solo 6
    # materiales: .001 negro (tyres/glasses/bottom), .002 cromado (rin
    # COMPARTIDO con chassis_Chrome/caliper -> reglas por NOMBRE de malla
    # pivot_/bone_ antes que genericas), .003 carpaint, .004 ROJO
    # (detach_door/hood/trunk -> carpaint blanco como el resto). Sin
    # mallas de faros nombradas (no hay flares, como Elise).
    "s2k": {
        "yaw_deg": 180.0,
        "target_len": 4.14,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("bone_caliper", "brake_disc", (0.35, 0.35, 0.37)),
            ("pivot_tyres", "tire", (0.05, 0.05, 0.05)),
            ("pivot_Chrome", "wheel_rim", (0.55, 0.55, 0.58)),
            ("glasses", "glass_windows", None),
            ("license_plate", "exterior_detail", (0.90, 0.92, 0.90)),
            ("rooftop", "interior_shell", None),
            ("chassis_bottom", "exterior_chassis", None),
            ("chassis_Chrome", "exterior_chassis", None),
            ("chassis_details", "exterior_detail", (0.30, 0.30, 0.32)),
            ("detach_", "carpaint_body", "white"),
            ("carpaint", "carpaint_body", "white"),
            ("Material.001", "exterior_detail", (0.05, 0.05, 0.06)),
            ("Material.002", "exterior_detail", (0.72, 0.73, 0.75)),
            ("Material.004", "carpaint_body", "white"),
            ("Material.003", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "exterior_detail", "exterior_chassis", "interior_shell",
        ],
        "mat_map": {},
    },
    # Nissan Skyline R32 GT-R 1989 (David_Holiday, uid
    # d739b0650f6b49e7a3b80d46106ed749, CC-BY): 25 mallas / 22714 tris SIN
    # decimar, escala ~1.37 (oriented_frame normaliza). Ruedas ya separadas
    # x3 piezas por esquina (Material.022 outer 1360 = tire, .020 inner
    # 1960 = rin, .044 cap 66) en ejes y=0/-3.56. Morro en -Y (faros
    # Material.007/.009 y=-4.43 vs barra roja .011 y=+1.17) -> yaw 180.
    # Cuerpo granate Material.003 -> blanco; techo .038 -> carpaint;
    # cristales .004; interior .046. Regla general Material.0 AL FINAL
    # (sustrito: tambien matchea .022/.020/...).
    "r32dh": {
        "yaw_deg": 180.0,
        "target_len": 4.53,
        "wheel_split": None,
        "wheel_split_extra": [],
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("Material.022", "tire", (0.05, 0.05, 0.05)),
            ("Material.020", "wheel_rim", (0.55, 0.55, 0.58)),
            ("Material.044", "wheel_rim", (0.30, 0.30, 0.32)),
            ("Material.003", "carpaint_body", "white"),
            ("Material.038", "carpaint_body", "white"),
            ("Material.004", "glass_windows", None),
            ("Material.046", "interior_shell", (0.18, 0.18, 0.19)),
            ("Material.001", "exterior_detail", (0.05, 0.05, 0.06)),
            ("Material.002", "exterior_chassis", (0.10, 0.10, 0.11)),
            ("Material.007", "light_front", (0.85, 0.85, 0.85)),
            ("Material.009", "light_front", (0.85, 0.60, 0.10)),
            ("Material.010", "light_front", (0.85, 0.85, 0.85)),
            ("Material.011", "light_tail", (0.70, 0.08, 0.05)),
            ("Material.012", "light_tail", (0.85, 0.85, 0.85)),
            ("Material.013", "light_tail", (0.85, 0.85, 0.85)),
            ("Material.005", "exterior_detail", (0.32, 0.32, 0.34)),
            ("Material.0", "exterior_detail", (0.40, 0.40, 0.42)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "light_front",
            "light_tail", "interior_shell", "exterior_detail",
            "exterior_chassis",
        ],
        "mat_map": {},
    },
    # Ford Focus RS (amogusstrikesback2, uid 2f018e569a8443589b5595b996af80cb,
    # CC-BY): 29 mallas / 33840 tris, nombres semanticos (chassis_carpaint,
    # Wheel_FL_tyre, bone_caliper_FL, detach_bumper_F/B, detach_Wing_B,
    # lights_*). Ruedas ya separadas por esquina (tyre d0.674 + details d0.535
    # + caliper). Morro en -Y (bumper_F y=-1.89, ruedas FL/FR y=-1.32;
    # aleron y bumper_B y=+1.86) -> yaw 180. El objeto
    # lights_position_front_and_back_glows mezcla faros y pilotos en una sola
    # malla -> light_front; los glows traseros (brakes/back/reverse) -> light_tail.
    "focusrs": {
        "yaw_deg": 180.0,
        "target_len": 4.38,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("bone_caliper", "brake_disc", (0.35, 0.35, 0.37)),
            ("wheel_fl_details", "wheel_rim", (0.28, 0.29, 0.31)),
            ("wheel_fr_details", "wheel_rim", (0.28, 0.29, 0.31)),
            ("wheel_bl_details", "wheel_rim", (0.28, 0.29, 0.31)),
            ("wheel_br_details", "wheel_rim", (0.28, 0.29, 0.31)),
            ("detach_wing", "exterior_detail", (0.10, 0.10, 0.11)),
            ("lights_reverse_glows", "light_tail", (0.85, 0.85, 0.85)),
            ("lights_brakes_glows", "light_tail", (0.75, 0.08, 0.05)),
            ("lights_position_back_glows", "light_tail", (0.75, 0.08, 0.05)),
            ("lights_position_front_and_back_glows", "light_front",
             (0.85, 0.85, 0.85)),
            ("licenseplate", "exterior_plate", None),
            ("_bottom", "exterior_chassis", (0.08, 0.08, 0.09)),
            ("carpaint", "carpaint_body", "white"),
            ("_tyre", "tire", (0.045, 0.045, 0.045)),
            ("glasses_glass", "glass_windows", (0.10, 0.11, 0.13)),
            ("_details", "exterior_detail", (0.20, 0.20, 0.21)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "exterior_chassis", "exterior_detail", "exterior_plate",
            "light_front", "light_tail", "glass_windows",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.80), ("exterior_detail", 0.70),
        ],
    },
    # Porsche 911 Carrera (964) (s0h1o9b, uid 5d90416b06854a369e566d3fa286c692,
    # CC-BY): 25 mallas / 6488 tris, materiales semanticos (body, windows,
    # lights, tyres, rims). Ruedas por EJE fusionadas izq+der en un objeto
    # (Cylinder.002 delante y=+1.16, Cylinder.003 detras y=-1.25): el motor
    # parte por clusteres conectados -> 4 ruedas. Morro en -Y (FenderFL
    # y=-2.07, escape y=+2.04, BumperR y=+2.22) -> yaw 180. Luces fusionadas
    # en una malla (ext.001_lights, d_y=4.19) -> light_front. Sin decimado:
    # 6.5k << 40k.
    "p964": {
        "yaw_deg": 180.0,
        "target_len": 4.29,
        "wheel_split": None,
        # Ruedas por EJE fusionadas izq+der (Cylinder.003 delante y=-1.25,
        # Cylinder.002 detras y=+1.16): 2 cortes por eje en coords locales
        # del mesh (centro del bbox del mesh; eje de rueda en X, radio en
        # plano Y-Z). Neumaticos r=0.34, llantas r=0.26.
        "wheel_split_extra": [
            {"mesh": "Cylinder.003_tyres_0", "prefix": "wtire_f",
             "rest_mat": "exterior_chassis",
             "cuts": [(1, 1, 0.99, 0.0, 0.0), (-1, -1, -0.99, 0.0, 0.0)],
             "r_cut": 0.40, "half_w": 0.30},
            {"mesh": "Cylinder.002_tyres_0", "prefix": "wtire_r",
             "rest_mat": "exterior_chassis",
             "cuts": [(1, 1, 0.94, 0.0, 0.0), (-1, -1, -0.94, 0.0, 0.0)],
             "r_cut": 0.40, "half_w": 0.30},
            {"mesh": "Cylinder.003_rims_0", "prefix": "wrim_f",
             "rest_mat": "exterior_chassis",
             "cuts": [(1, 1, 0.98, 0.0, 0.0), (-1, -1, -0.98, 0.0, 0.0)],
             "r_cut": 0.32, "half_w": 0.30},
            {"mesh": "Cylinder.002_rims_0", "prefix": "wrim_r",
             "rest_mat": "exterior_chassis",
             "cuts": [(1, 1, 0.94, 0.0, 0.0), (-1, -1, -0.94, 0.0, 0.0)],
             "r_cut": 0.32, "half_w": 0.30},
        ],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("_tyres", "tire", (0.045, 0.045, 0.045)),
            ("_rims", "wheel_rim", (0.30, 0.31, 0.33)),
            ("_lights", "light_front", (0.90, 0.85, 0.75)),
            ("_windows", "glass_windows", (0.10, 0.11, 0.13)),
            ("_body", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "light_front",
            "glass_windows",
        ],
        "mat_map": {},
    },
    # Lamborghini Veneno (adamharmstrong, uid b7f7df0f7fe44d9aa8a2c7d982856c0c,
    # CC-BY): 17 mallas / 7483 tris, mm-scale (largo 0.115) -> target_len 4.79.
    # Materiales: Car_Body_blinn (cuerpo+capo+puertas+aleron+hubs), Tire_lambert
    # x4 por esquina, Glass_blinn. Morro en +Y (capo y=+0.041, parabrisas
    # y=+0.023; aleron y=-0.05) -> yaw 0. Hubs comparten material del cuerpo:
    # reglas exactas de hubcap antes que la generica. Sin mallas de luces
    # (incorporadas al cuerpo; fallo menor ya perdonado por el admin). Sin
    # decimado: 7.5k << 40k.
    "veneno": {
        "yaw_deg": 0.0,
        "target_len": 4.79,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("hubcap", "wheel_rim", (0.20, 0.20, 0.22)),
            ("tire_", "tire", (0.045, 0.045, 0.045)),
            ("windshield", "glass_windows", (0.10, 0.11, 0.13)),
            ("spoiler", "carpaint_body", "white"),
            ("_car_body", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "glass_windows",
        ],
        "mat_map": {},
    },
    # Suzuki Escudo Pikes Peak (maregajavier, uid 84d8aa5caa0441238ff62a1c64f5423a,
    # CC-BY): 12 mallas / 2600 tris. Ruedas por esquina x2 piezas (tara
    # Material.004/.009/.011/.013 d1.16-1.32, rin .005/.008/.010/.012 d0.95-1.09).
    # Morro en -Y: overhang delantero 1.61 vs 2.00 y neumaticos traseros
    # mayores (1.32 vs 1.16, tipico del Pikes Peak) -> yaw 180. Aleron alto
    # Object_4. Sin decimado: 2.6k << 40k.
    "escudo": {
        "yaw_deg": 180.0,
        "target_len": 4.00,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("material.004", "tire", (0.045, 0.045, 0.045)),
            ("material.009", "tire", (0.045, 0.045, 0.045)),
            ("material.011", "tire", (0.045, 0.045, 0.045)),
            ("material.013", "tire", (0.045, 0.045, 0.045)),
            ("material.005", "wheel_rim", (0.55, 0.55, 0.58)),
            ("material.008", "wheel_rim", (0.55, 0.55, 0.58)),
            ("material.010", "wheel_rim", (0.55, 0.55, 0.58)),
            ("material.012", "wheel_rim", (0.55, 0.55, 0.58)),
            ("material.001", "carpaint_body", "white"),
            ("material.003", "exterior_detail", (0.60, 0.61, 0.63)),
            ("material.002", "exterior_detail", (0.15, 0.15, 0.16)),
            ("material", "exterior_chassis", (0.10, 0.10, 0.11)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_detail",
            "exterior_chassis",
        ],
        "mat_map": {},
    },
    # BMW M3 GT2 (amogusstrikesback2, uid 82726cd7ebd04c4f92ab0ce0a1517a98,
    # CC-BY): 15 mallas / 11382 tris, escala x100 (largo 461). Ruedas por
    # esquina x2 piezas: mat_0 (d65, exterior) = neumatico, mat_1 (d54,
    # interior) = llanta. Morro en -Y: overhang delantero 87.5 vs 103.9
    # -> yaw 180. Sin decimado: 11.4k << 40k.
    "m3gt2": {
        "yaw_deg": 180.0,
        "target_len": 4.61,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("mat_0", "tire", (0.045, 0.045, 0.045)),
            ("mat_1", "wheel_rim", (0.35, 0.36, 0.38)),
            ("mat_2", "carpaint_body", "white"),
            ("mat_5", "exterior_detail", (0.85, 0.85, 0.85)),
            ("mat_9", "exterior_chassis", (0.08, 0.08, 0.09)),
            ("mat_4", "exterior_detail", (0.20, 0.20, 0.21)),
            ("mat_3", "interior_shell", (0.30, 0.30, 0.32)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "exterior_detail",
            "exterior_chassis", "interior_shell",
        ],
        "mat_map": {},
    },
    # Hyundai i20 (amogusstrikesback2, uid ebed05a17ac14cbdbd8f921864e68f2b,
    # CC-BY): 92 mallas / ~30k tris, escala x100, estilo Assetto Corsa
    # (LOD_A + variantes _DAMAGE/_BROKEN/shattered que se dropean). Ruedas
    # por esquina x4 piezas con nombre (WHEEL_FL/FR/BL/BR + TYRE/WHEEL/
    # ROTOR/BRAKE_CALIPER). Morro en +Y (FRONTBUMPER y=+0.018, WHEEL_FL/FR
    # y=+0.013; BOOT/CHASSIS_lights y=-0.016) -> yaw 0. Luces por malla:
    # BODY_mm_lights delante, CHASSIS/BOOT_mm_lights detras.
    "i20": {
        "yaw_deg": 0.0,
        "target_len": 4.05,
        "wheel_split": None,
        "wheel_split_extra": [],
        "drop_substr": ["_DAMAGE_", "shattered", "BROKEN"],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("_tyre_", "tire", (0.045, 0.045, 0.045)),
            ("_wheel_", "wheel_rim", (0.55, 0.55, 0.58)),
            ("_rotor_", "brake_disc", (0.40, 0.40, 0.42)),
            ("_caliper", "brake_caliper", (0.70, 0.10, 0.10)),
            ("body_mm_lights", "light_front", (0.90, 0.87, 0.78)),
            ("chassis_mm_lights", "light_tail", (0.75, 0.08, 0.05)),
            ("boot_mm_lights", "light_tail", (0.75, 0.08, 0.05)),
            ("brakes_mm_lights", "light_tail", (0.75, 0.08, 0.05)),
            ("_windows", "glass_windows", (0.10, 0.11, 0.13)),
            ("_cab_", "interior_shell", (0.25, 0.25, 0.27)),
            ("_badges", "exterior_detail", (0.20, 0.20, 0.21)),
            ("_misc_", "exterior_detail", (0.20, 0.20, 0.21)),
            ("_ext_", "carpaint_body", "white"),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "brake_caliper", "light_front", "light_tail", "glass_windows",
            "interior_shell", "exterior_detail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.85),
        ],
    },
    # Mazda 3 BP (ImperialBlue3D, uid 4557b1ab51cc4f5a8c5373a2c5cfc8eb,
    # CC-BY): 1 malla / 3564 tris, largo 4.99. Ruedas fusionadas en el cuerpo:
    # wheel_split con cortes medidos por sonda (±0.93, ±1.50, z -0.51);
    # prefijo por defecto wheel_cut -> rin/neumatico por radio automatico.
    # Morro en +Y (faro brillante 25 px en +Y vs 0 en -Y) -> yaw 0. Ventanas
    # integradas en la misma malla/material (fallo menor, lamina para el
    # admin). Sin decimado: 3.6k << 40k.
    "mazda3": {
        "yaw_deg": 0.0,
        "target_len": 4.66,
        "wheel_split": {
            "mesh": "Object_2",
            "cuts": [
                (1, 1, 0.930, 1.507, -0.513),
                (-1, 1, -0.930, 1.507, -0.513),
                (1, -1, 0.930, -1.483, -0.514),
                (-1, -1, -0.930, -1.483, -0.514),
            ],
            "r_cut": 0.45,
            "half_w": 0.18,
        },
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("material.001", "carpaint_body", "white"),
        ],
        "force_opaque_targets": ["carpaint_body"],
        "mat_map": {},
    },
    # Subaru Impreza WRC 2008 (Car2022, uid 0e51cd4c51274256b658ee4b423610cf,
    # CC-BY): 6 mallas / 9648 tris, largo 17.77 (x0.25). Ruedas fusionadas en
    # Object_2 (4 clusters medidos: ±3.39, ±5.105, z -0.783; r95 1.02 ->
    # r_cut 1.30). Morro en +Y (faro brillante 100 px en +Y vs 0 en -Y;
    # mayor silueta en -Y por el aleron) -> yaw 0. Materiales Gdbf: 0171
    # azul = carroceria, 0101 gris = detalles/interior, 0011 gris = chasis,
    # 0181 menta = cristales. Sin decimado: 9.6k << 40k.
    "impreza08": {
        "yaw_deg": 0.0,
        "target_len": 4.44,
        "wheel_split": {
            "mesh": "Object_2",
            "cuts": [
                (1, 1, 3.390, 5.105, -0.783),
                (-1, 1, -3.391, 5.105, -0.783),
                (1, -1, 3.390, -5.105, -0.783),
                (-1, -1, -3.391, -5.105, -0.783),
            ],
            "r_cut": 1.30,
            "half_w": 0.55,
        },
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("gdbf0181", "glass_windows", (0.10, 0.11, 0.13)),
            ("gdbf0171", "carpaint_body", "white"),
            ("gdbf0101", "exterior_detail", (0.20, 0.20, 0.21)),
            ("gdbf0081", "exterior_detail", (0.55, 0.56, 0.58)),
            ("gdbf0121", "exterior_detail", (0.55, 0.56, 0.58)),
            ("gdbf0011", "exterior_chassis", (0.08, 0.08, 0.09)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "glass_windows", "exterior_detail",
            "exterior_chassis",
        ],
        "mat_map": {},
    },
    # Toyota Celica GT-Four (Car2022, uid 61dd3dc3c803421f9006102571ce3ffa,
    # CC-BY): 172 mallas / 44600 tris, materiales semanticos (Car_Body_Paint,
    # Lights_Pod/Glass, Window_Glass, Tarmac_Wheel/Tyre_Wall/Tyre_Tread,
    # Discs, Matt, Mattext, bare_metal, cloth, metal). Ruedas por esquina x4
    # piezas. Morro en +Y (Lights_Pod y=+1.95; pilotos y=-0.85) -> yaw 0.
    # OJO: "matt" es subcadena de "mattext" -> regla mattext primero.
    # Decimado 44.6k -> <=40k.
    "celica": {
        "yaw_deg": 0.0,
        "target_len": 4.42,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("mattext", "exterior_detail", (0.20, 0.20, 0.21)),
            ("matt", "interior_shell", (0.22, 0.22, 0.24)),
            ("car_body_paint", "carpaint_body", "white"),
            ("lights_pod", "light_front", (0.85, 0.85, 0.85)),
            ("lights_glass", "light_front", (0.90, 0.87, 0.78)),
            ("window_glass", "glass_windows", (0.10, 0.11, 0.13)),
            ("tarmac_wheel", "wheel_rim", (0.35, 0.36, 0.38)),
            ("tyre_wall", "tire", (0.045, 0.045, 0.045)),
            ("tyre_tread", "tire", (0.045, 0.045, 0.045)),
            ("discs", "brake_disc", (0.40, 0.40, 0.42)),
            ("bare_metal", "exterior_detail", (0.60, 0.61, 0.63)),
            ("cloth", "interior_shell", (0.25, 0.25, 0.27)),
            ("metal", "exterior_detail", (0.55, 0.56, 0.58)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "tire", "brake_disc",
            "light_front", "glass_windows", "interior_shell",
            "exterior_detail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.85), ("exterior_detail", 0.70),
            ("interior_shell", 0.70),
        ],
    },
    # Ferrari 360 Modena (tangwang920, uid 47ddc201c2664c518e1058542431663d,
    # CC-BY): 172 mallas / ~69k tris, mm-scale (largo 0.044 -> x101.7).
    # Materiales: material_13 = cuerpo (3 piezas), material_10 = ruedas x4
    # por esquina (mm: ±0.008, ±0.012/0.014), int1/Leather_Mat0/leather_Black
    # = interior (domina el conteo), misc = detalle. Morro en +Y (overhang
    # 0.008 delante vs 0.010 detras) -> yaw 0. Sin mallas de luces (fallo
    # menor perdonado). Decimado fuerte del interior: 69k -> <=40k.
    "f360": {
        "yaw_deg": 0.0,
        "target_len": 4.477,
        "wheel_split": None,
        "wheel_split_extra": [],
        "rules_on": "material",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("material_13", "carpaint_body", "white"),
            ("material_10", "wheel_rim", (0.35, 0.36, 0.38)),
            ("int1", "interior_shell", (0.22, 0.22, 0.24)),
            ("leather", "interior_shell", (0.25, 0.25, 0.27)),
            ("misc", "exterior_detail", (0.20, 0.20, 0.21)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "wheel_rim", "interior_shell",
            "exterior_detail",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.68), ("interior_shell", 0.25),
            ("wheel_rim", 0.90), ("exterior_detail", 0.50),
        ],
    },
    # BMW Serie 5 (F11) Touring 2010 (szymonpasterczyk, uid
    # 0d67f00d9ab448e9ab1f5d6c4d9d2971, CC-BY): 20 mallas / 74078 tris.
    # Ruedas fusionadas en el cuerpo Object_2 (clusters simetricos medidos:
    # ±0.945/±0.962, ±1.459/-1.511, z -0.704). Morro en -Y (overhang 0.93
    # vs 0.98 y barra roja de pilotos Object_13/16 en y=+2.10) -> yaw 180.
    # Cada malla tiene 1 material -> rules_on "mesh". Decimado 74k -> <=40k.
    "f11": {
        "yaw_deg": 180.0,
        "target_len": 4.93,
        "wheel_split": {
            "mesh": "Object_2",
            "cuts": [
                (1, 1, 0.945, 1.459, -0.704),
                (-1, 1, -0.962, 1.459, -0.704),
                (1, -1, 0.945, -1.511, -0.704),
                (-1, -1, -0.962, -1.511, -0.704),
            ],
            "r_cut": 0.42,
            "half_w": 0.30,
        },
        "wheel_split_extra": [],
        "rules_on": "mesh",
        "ao_bake": ["carpaint_body"],
        "keep_tex": [],
        "strip_pbr": True,
        "force_opaque": [],
        "rules": [
            ("object_13", "light_tail", (0.75, 0.08, 0.05)),
            ("object_16", "light_tail", (0.80, 0.05, 0.05)),
            ("object_8", "carpaint_body", "white"),
            ("object_14", "glass_windows", (0.10, 0.11, 0.13)),
            ("object_7", "interior_shell", (0.22, 0.22, 0.24)),
            ("object_5", "interior_shell", (0.30, 0.30, 0.32)),
            ("object_9", "exterior_detail", (0.55, 0.56, 0.58)),
            ("object_12", "exterior_detail", (0.55, 0.56, 0.58)),
            ("object_3", "exterior_detail", (0.40, 0.41, 0.43)),
            ("object_4", "exterior_chassis", (0.08, 0.08, 0.09)),
            ("object_15", "exterior_chassis", (0.08, 0.08, 0.09)),
            ("object_2", "exterior_chassis", (0.10, 0.10, 0.11)),
        ],
        "force_opaque_targets": [
            "carpaint_body", "glass_windows", "light_tail",
            "interior_shell", "exterior_detail", "exterior_chassis",
        ],
        "mat_map": {},
        "decimate_mat_rules": [
            ("carpaint_body", 0.34), ("exterior_chassis", 0.40),
            ("exterior_detail", 0.42), ("interior_shell", 0.30),
            ("glass_windows", 0.60), ("light_tail", 0.80),
        ],
    },
}

# ------------------------------------------------------------- utilidades


def log(*a):
    print("[pipeline]", *a, flush=True)


def import_glb(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [ob for ob in bpy.context.scene.objects if ob.type == "MESH"]
    log("import:", len(meshes), "meshes")
    return meshes


def bake_world_transform(meshes):
    """Aplica la jerarquia de empties: coordenadas de mundo, sin padres."""
    bpy.ops.object.select_all(action="DESELECT")
    for ob in meshes:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    for ob in meshes:
        mw = ob.matrix_world.copy()
        ob.parent = None
        ob.matrix_world = mw
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    log("transforms horneados")


def world_verts(ob, deps=None):
    mw = np.array(ob.matrix_world)
    return np.array([(mw @ np.array([*c, 1.0]))[:3]
                     for c in (vt.co for vt in ob.data.vertices)])


def oriented_frame(meshes, yaw_deg, target_len):
    """Gira yaw, reescala a longitud real, centra X/Y y baja el origen a
    0.45*altura sobre el suelo."""
    allv = np.vstack([world_verts(ob) for ob in meshes])
    if abs(yaw_deg) > 1e-6:
        th = math.radians(yaw_deg)
        R = np.array([[math.cos(th), -math.sin(th), 0, 0],
                      [math.sin(th), math.cos(th), 0, 0],
                      [0, 0, 1, 0], [0, 0, 0, 1]])
        for ob in meshes:
            ob.data.transform(Matrix(R.T))
        R3 = R[:3, :3]
        allv = allv @ R3.T
    allv = np.vstack([world_verts(ob) for ob in meshes])
    ext = allv.max(0) - allv.min(0)
    axis = int(np.argmax(ext[:2]))
    log("eje de longitud: %s ext=%s" % ("XY"[axis], ext.round(3).tolist()))
    assert axis == 1, "la longitud debe quedar en Y tras el yaw del preset"
    s = target_len / ext[1]
    for ob in meshes:
        ob.data.transform(Matrix.Diagonal((s, s, s, 1)))
    allv = np.vstack([world_verts(ob) for ob in meshes])
    ctr = (allv.min(0) + allv.max(0)) / 2
    hgt = allv[:, 2].max() - allv[:, 2].min()
    off = Vector((-ctr[0], -ctr[1], -(allv[:, 2].min() + 0.45 * hgt)))
    for ob in meshes:
        ob.data.transform(Matrix.Translation(off))
    log("escala %.4f -> ext final %s" % (s, (allv.max(0) - allv.min(0)).round(3).tolist()))
    return s


def detect_wheel_cut(ob, params, scale):
    """Clusters de rueda del mesh fusionado: banda baja (0.46*h, banda que
    verifico la sonda previa) y media por cuadrante. Validado con numeros:
    ejes medidos a +-0.48*escala en X y -1.17/+1.01*escala en Y."""
    v = world_verts(ob)
    ctr = (v.min(0) + v.max(0)) / 2
    vc = v - ctr
    hgt = vc[:, 2].max() - vc[:, 2].min()
    band = vc[vc[:, 2] < vc[:, 2].min() + 0.46 * hgt]
    cuts = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            c = band[(band[:, 0] * sx > 0) & (band[:, 1] * sy > 0)]
            assert len(c) > 200, "cluster de rueda vacio %s%s" % (sx, sy)
            cx, cy = float(c[:, 0].mean()), float(c[:, 1].mean())
            near = band[(np.abs(band[:, 0] - cx) < 0.22) &
                        (np.abs(band[:, 1] - cy) < 0.32)]
            cz = float(near[:, 2].mean())
            cuts.append((sx, sy, cx, cy, cz))
    assert len(cuts) == 4
    L = (v.max(0) - v.min(0))[1]
    r_cut = params["r_cut_frac"] * L
    half_w = params["half_w_frac"] * L
    log("cortes de rueda:", [(c[0], c[1], round(c[2], 3), round(c[3], 3), round(c[4], 3)) for c in cuts],
        "r=%.3f hw=%.3f" % (r_cut, half_w))
    return cuts, r_cut, half_w


def split_wheels(ob, cuts, r_cut, half_w, body_mat_name, prefix="wheel_cut"):
    """Corta las ruedas del mesh con bmesh: caras totalmente dentro del
    cilindro de cada cluster -> 4 objetos nuevos con UVs y material.
    prefix permite varios splits por coche (S15: rin/neumatico/disco/caliper
    en mallas separadas, cada una con las 4 ruedas fusionadas)."""
    import bmesh
    me = ob.data
    vv0 = np.array([vt.co[:] for vt in me.vertices])
    ctr = (vv0.min(0) + vv0.max(0)) / 2
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv.active
    wheel_faces = [[] for _ in range(4)]
    for f in bm.faces:
        vs = np.array([v.co[:] for v in f.verts]) - ctr
        for idx, (sx, sy, wx, wy, wz) in enumerate(cuts):
            d = np.sqrt((vs[:, 1] - wy) ** 2 + (vs[:, 2] - wz) ** 2)
            if (np.abs(vs[:, 0] - wx) < half_w).all() and (d < r_cut).all():
                wheel_faces[idx].append(f)
                break
    new_obs = []
    for idx in range(4):
        faces = wheel_faces[idx]
        if not faces:
            continue
        bm2 = bmesh.new()
        vmap = {}
        uv2 = None
        for f in faces:
            try:
                nf = bm2.faces.new([vmap.setdefault(v, bm2.verts.new(v.co))
                                    for v in f.verts])
            except ValueError:
                continue
            nf.material_index = f.material_index
            if uv:
                if uv2 is None:
                    uv2 = bm2.loops.layers.uv.new("UVMap")
                for lo, nlo in zip(f.loops, nf.loops):
                    nlo[uv2].uv = lo[uv].uv
        nm = bpy.data.meshes.new("%s_%d" % (prefix, idx))
        bm2.to_mesh(nm)
        bm2.free()
        for m in me.materials:
            nm.materials.append(m)
        nobj = bpy.data.objects.new("%s_%d" % (prefix, idx), nm)
        bpy.context.scene.collection.objects.link(nobj)
        new_obs.append(nobj)
    # borrar del body las caras cortadas + vertices sueltos
    kill = [f for fl in wheel_faces for f in fl]
    bmesh.ops.delete(bm, geom=kill, context="FACES")
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(bm, geom=loose, context="VERTS")
    bm.to_mesh(me)
    bm.free()
    me.update()
    log("ruedas cortadas: %d piezas, body queda con %d caras"
        % (len(new_obs), len(me.polygons)))
    return new_obs


def vert_noself(nm):
    return nm


def make_mat(name, rgba=None):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    if rgba:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
    return m


def build_mat_map(meshes, rules, on="material"):
    """Reglas (substr, nuevo_nombre, modo) sobre el nombre del material de
    cada malla (on="material") o de la propia malla (on="mesh": rips con un
    unico material compartido y el 'material' codificado en el nombre),
    primera coincidencia gana (case-insensitive). El modo puede ser ademas
    una tupla/lista RGB 0-1: material plano de ese color (FTO). Devuelve un
    mat_map {malla: (nuevo, modo)} equivalente para apply_mat_map."""
    out = {}
    for ob in meshes:
        if on == "mesh":
            hay = ob.name
        else:
            src = ob.data.materials[0] if ob.data.materials else None
            if src is None:
                continue
            hay = src.name
        for sub, newname, mode in rules:
            if sub.lower() in hay.lower():
                out[ob.name] = (newname, mode)
                break
    return out


def apply_mat_map(meshes, mat_map, force_opaque=(), force_opaque_targets=()):
    """Clasificacion por nombre (contrato de model.c). Rename-only conserva
    color, textura y alpha del material original (in-place). Modos:
      white        -> material nuevo blanco (carroceria monocolor)
      flat_tex     -> conserva el color base, textura blanca plana despues
      white_keep_v -> recolor hue->blanco de su textura conservando V
      white_lift_v -> igual, elevando V x lift a nivel blanco pintura
      white_pure   -> blanco puro sin textura (vinilos pintados fuera)"""
    by_name = {ob.name: ob for ob in meshes}
    # Modelos con UN material compartido por varias mallas del mat_map
    # (rx8): duplicarlo por malla para que cada rename sea independiente.
    # Dedup por identidad del datablock, no por nombre: renombrar in-place
    # el datablock compartido cambia el nombre visto por las mallas
    # siguientes (bug FTO: cascada de renombres sobre un solo material).
    seen = set()
    for oname in mat_map:
        ob = by_name.get(oname)
        if ob is None or not ob.data.materials or ob.data.materials[0] is None:
            continue
        src = ob.data.materials[0]
        if id(src) in seen:
            ob.data.materials[0] = src.copy()
        else:
            seen.add(id(src))
    for oname in force_opaque:
        ob = by_name.get(oname)
        if ob is not None and ob.data.materials and ob.data.materials[0]:
            m = ob.data.materials[0]
            m.blend_method = "OPAQUE"
            # bpy >= 4.2/5.0: el exportador glTF lee surface_render_method
            try:
                m.surface_render_method = "DITHERED"
            except AttributeError:
                pass
    for oname, (newname, mode) in mat_map.items():
        ob = by_name.get(oname)
        if ob is None or not ob.data.materials or ob.data.materials[0] is None:
            continue
        src = ob.data.materials[0]
        if mode is None:
            src.name = newname
            continue
        if mode == "white":
            dst = make_mat(newname)
            bsdf = next(n for n in dst.node_tree.nodes
                        if n.type == "BSDF_PRINCIPLED")
            bsdf.inputs["Base Color"].default_value = (0.90, 0.90, 0.90, 1.0)
        elif isinstance(mode, (list, tuple)):
            dst = make_mat(newname, tuple(mode))
            dst.blend_method = "OPAQUE"
            try:
                dst.surface_render_method = "DITHERED"
            except AttributeError:
                pass
        elif mode == "flat_tex":
            src.name = newname
            dst = src
        elif mode in ("white_keep_v", "white_lift_v"):
            src.name = newname
            dst = src
            img = None
            if src.use_nodes:
                bsdf = next((n for n in src.node_tree.nodes
                             if n.type == "BSDF_PRINCIPLED"), None)
                if bsdf:
                    sock = bsdf.inputs["Base Color"]
                    while sock.is_linked:
                        nd = sock.links[0].from_node
                        if nd.type == "TEX_IMAGE" and nd.image:
                            img = nd.image
                            break
                        sock = (nd.inputs["Color"]
                                if "Color" in nd.inputs else nd.inputs[0])
            if img:
                recolor_white_keep_v(img, lift=1.75 if mode == "white_lift_v"
                                     else 1.0)
        elif mode == "white_pure":
            dst = make_mat(newname)
            bsdf = next(n for n in dst.node_tree.nodes
                        if n.type == "BSDF_PRINCIPLED")
            for lk in list(bsdf.inputs["Base Color"].links):
                dst.node_tree.links.remove(lk)
            bsdf.inputs["Base Color"].default_value = (1, 1, 1, 1)
        else:
            continue
        if dst is not src:
            ob.data.materials.clear()
            ob.data.materials.append(dst)
    for ob in meshes:
        base = ob.name.split(".")[0]
        if base.startswith("wheel_cut_") and ob.name not in mat_map:
            assign_wheel_materials(ob)
    for ob in meshes:
        if not ob.data.materials or ob.data.materials[0] is None:
            continue
        m = ob.data.materials[0]
        if ob.name in force_opaque or m.name in force_opaque_targets:
            m.blend_method = "OPAQUE"
            try:
                m.surface_render_method = "DITHERED"
            except AttributeError:
                pass


def recolor_white_keep_v(img, lift=1.0):
    """Patron evo9 §5: hue con saturacion -> blanco conservando V.
    lift>1 eleva el V de los px recolorados (pintura original oscura ->
    nivel blanco pintura para que los tintes del motor no salgan apagados)."""
    px = np.array(img.pixels[:], dtype=np.float32).reshape(
        img.size[1], img.size[0], img.channels)
    rgb = px[..., :3]
    mx = rgb.max(2)
    mn = rgb.min(2)
    d = np.maximum(mx - mn, 1e-9)
    sat = (mx - mn) / np.maximum(mx, 1e-9)
    mask = (sat > 0.25) & (mx > 0.2)
    out = rgb.copy()
    vv = np.clip(mx[mask] * lift, 0.0, 0.93)
    out[mask] = vv[..., None] * np.ones((mask.sum(), 3))
    # el canal alfa intacto
    if img.channels == 4:
        px[..., :3] = out
    else:
        px[..., :3] = out
    img.pixels[:] = px.ravel()
    img.pack()
    log("recolor blanco: %d/%d px tocados en %s" % (mask.sum(), mask.size, img.name))


def assign_wheel_materials(ob):
    """Rin (< 0.55 r) vs neumatico por distancia radial al eje X local."""
    me = ob.data
    v = np.array([vt.co[:] for vt in me.vertices])
    ax = v[:, 0].mean()
    plane = v[:, 1:].copy()
    ctr = (plane.min(0) + plane.max(0)) / 2
    d = np.sqrt(((plane - ctr) ** 2).sum(1))
    rmax = np.percentile(d, 95)
    rim = make_mat("wheel", (0.30, 0.31, 0.33))
    tire = make_mat("tire", (0.03, 0.03, 0.03))
    me.materials.clear()
    me.materials.append(rim)
    me.materials.append(tire)
    for p in me.polygons:
        dd = d[list(p.vertices)].mean()
        p.material_index = 0 if dd < 0.55 * rmax else 1
    log("wheel_cut: rin/neumatico por radio r95=%.3f" % rmax)


def flat_white_textures(meshes, names, res=256):
    """Textura blanca plana para los materiales de carroceria: el tinte del
    motor (texelColor*colDiffuse) necesita texture.id != 0 (ApplyTint) y el
    bake de vinilos (vinyl.c) necesita un albedo real. Blender 5.0 quito el
    bake AO legacy: el sombreado fino lo da el shader del coche."""
    img = bpy.data.images.new("body_white", res, res, alpha=False)
    img.colorspace_settings.name = "sRGB"
    px = np.ones((res, res, 4), dtype=np.float32)
    img.pixels[:] = px.ravel()
    img.pack()
    for ob in meshes:
        if not ob.data.materials or ob.data.materials[0] is None:
            continue
        m = ob.data.materials[0]
        if ob.name not in names and m.name not in names:
            continue
        ntree = m.node_tree
        bsdf = next(n for n in ntree.nodes if n.type == "BSDF_PRINCIPLED")
        tex = ntree.nodes.new("ShaderNodeTexImage")
        tex.image = img
        for lk in list(bsdf.inputs["Base Color"].links):
            ntree.links.remove(lk)
        ntree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
        log("textura blanca plana en", ob.name)
    return img


def strip_pbr(meshes):
    """Quita metallicRoughness/normal/specular de los materiales: el shader
    toon del juego es flat y un metallic=1 heredado vuelve el coche un espejo
    oscuro (hallazgo rx8 en A/B de laminas Cycles)."""
    for ob in meshes:
        for m in ob.data.materials:
            if m is None or not m.use_nodes:
                continue
            bsdf = next((n for n in m.node_tree.nodes
                         if n.type == "BSDF_PRINCIPLED"), None)
            if bsdf is None:
                continue
            for sock_name in ("Metallic", "Roughness", "Normal",
                              "Specular IOR Level"):
                sock = bsdf.inputs.get(sock_name)
                if sock is None:
                    continue
                for lk in list(sock.links):
                    m.node_tree.links.remove(lk)
            bsdf.inputs["Metallic"].default_value = 0.0
            bsdf.inputs["Roughness"].default_value = 0.85


def strip_textures(meshes, keep_substrs):
    """Quita las texturas (nodos imagen) de los materiales cuyo nombre no
    casa con keep_substrs: el look toon es flat y un rip con 79 materiales
    semanticos arrastra 78 imagenes (15 MB) que el shader del juego no usa.
    Luces y cristales conservan su textura (emision/forma)."""
    if not keep_substrs:
        return
    kept = dropped = 0
    for ob in meshes:
        for m in ob.data.materials:
            if m is None or not m.use_nodes:
                continue
            low = m.name.lower()
            if any(k in low for k in keep_substrs):
                kept += 1
                continue
            for n in list(m.node_tree.nodes):
                if n.type == "TEX_IMAGE":
                    for out in list(n.outputs):
                        for lk in list(out.links):
                            m.node_tree.links.remove(lk)
                    m.node_tree.nodes.remove(n)
                    dropped += 1
    log("strip_textures: %d materiales con textura conservada, %d nodos fuera"
        % (kept, dropped))


def drop_meshes(meshes, substrs):
    """Borra mallas cuyo nombre contenga algun substr (LODs alternativos,
    variantes blur). Devuelve las que quedan."""
    kill = [ob for ob in meshes
            if any(s in ob.name for s in substrs)]
    for ob in kill:
        bpy.data.objects.remove(ob, do_unlink=True)
    log("drop_substr %s: %d mallas fuera, quedan %d"
        % (substrs, len(kill), len(meshes) - len(kill)))
    return [ob for ob in meshes if ob not in kill]


def drop_by_material(meshes, substrs):
    """Borra mallas cuyo MATERIAL contenga algun substr (rips con bahia de
    motor completa bajo un capo que el juego dibuja cerrado). Devuelve las
    que quedan."""
    kill = []
    for ob in meshes:
        for m in ob.data.materials:
            if m is not None and any(s in m.name.lower()
                                     for s in substrs):
                kill.append(ob)
                break
    for ob in kill:
        bpy.data.objects.remove(ob, do_unlink=True)
    log("drop_matsubstr %s: %d mallas fuera, quedan %d"
        % (substrs, len(kill), len(meshes) - len(kill)))
    return [ob for ob in meshes if ob not in kill]


def build_decimate_plan(meshes, rules):
    """Reglas (substr, ratio) sobre el nombre de malla, primera coincidencia."""
    out = {}
    for ob in meshes:
        for sub, ratio in rules:
            if sub.lower() in ob.name.lower():
                out[ob.name] = ratio
                break
    return out


def apply_rules_per_slot(meshes, rules, force_opaque_targets=()):
    """Reglas por SLOT de material (mallas multi-material, Beat: rin+tire en
    la misma malla esquina). Para cada slot, la primera regla cuyo substr
    casa renombra in-place (mode None) o sustituye el slot por un material
    nuevo (tupla RGB / "white"), conservando material_index de las caras."""
    n_ren = n_new = 0
    for ob in meshes:
        for slot, m in enumerate(ob.data.materials):
            if m is None:
                continue
            for sub, newname, mode in rules:
                if sub.lower() not in m.name.lower():
                    continue
                if mode is None:
                    m.name = newname
                    n_ren += 1
                else:
                    if mode == "white":
                        dst = make_mat(newname)
                        bsdf = next(n for n in dst.node_tree.nodes
                                    if n.type == "BSDF_PRINCIPLED")
                        bsdf.inputs["Base Color"].default_value = (
                            0.90, 0.90, 0.90, 1.0)
                    elif isinstance(mode, (list, tuple)):
                        dst = make_mat(newname, tuple(mode))
                    else:
                        break
                    dst.blend_method = "OPAQUE"
                    try:
                        dst.surface_render_method = "DITHERED"
                    except AttributeError:
                        pass
                    ob.data.materials[slot] = dst
                    n_new += 1
                break
    for ob in meshes:
        for m in ob.data.materials:
            if m is not None and m.name.split(".")[0] in force_opaque_targets:
                m.blend_method = "OPAQUE"
                try:
                    m.surface_render_method = "DITHERED"
                except AttributeError:
                    pass
    log("rules_per_slot: %d renombres in-place, %d slots sustituidos"
        % (n_ren, n_new))


def build_decimate_plan_mat(meshes, rules):
    """Igual que build_decimate_plan pero sobre el nombre del MATERIAL
    (rips tipo S15 con 82 mallas Object_N sin semantica en el nombre)."""
    out = {}
    for ob in meshes:
        for m in ob.data.materials:
            if m is None:
                continue
            hit = None
            for sub, ratio in rules:
                if sub.lower() in m.name.lower():
                    hit = ratio
                    break
            if hit is not None:
                out[ob.name] = hit
                break
    return out


def decimate(meshes, plan, budget=40000):
    if not plan:
        return
    total = sum(len(p) for ob in meshes for p in [ob.data.polygons])
    for ob in meshes:
        ratio = plan.get(ob.name)
        if not ratio:
            continue
        mod = ob.modifiers.new("dec", "DECIMATE")
        mod.ratio = ratio
        mod.decimate_type = "COLLAPSE"
    for ob in meshes:
        if not plan.get(ob.name):
            continue
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.modifier_apply(modifier="dec")
    total2 = sum(len(ob.data.polygons) for ob in meshes)
    log("decimado: %d -> %d caras" % (total, total2))
    return total2


def verify(meshes):
    allv = np.vstack([world_verts(ob) for ob in meshes])
    tris = sum(sum(max(0, len(p.vertices) - 2) for p in ob.data.polygons)
               for ob in meshes)
    print("VERIFY tris=%d ext=%s zmin=%.3f zmax=%.3f"
          % (tris, (allv.max(0) - allv.min(0)).round(3).tolist(),
             allv[:, 2].min(), allv[:, 2].max()))
    return tris


def export(meshes, out_path, opaque_mats=()):
    bpy.ops.object.select_all(action="DESELECT")
    for ob in meshes:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.export_scene.gltf(
        filepath=out_path, use_selection=True, export_yup=True,
        export_format="GLB", export_animations=False,
        export_image_format="AUTO", export_materials="EXPORT",
        export_extras=False)
    if opaque_mats:
        mats = set()
        for ob in meshes:
            if ob.name in opaque_mats and ob.data.materials and ob.data.materials[0]:
                mats.add(ob.data.materials[0].name)
        strip_blend(out_path, mats)
    log("export:", out_path, os.path.getsize(out_path), "bytes")


def strip_blend(path, names):
    """bpy 4.2+/5.0 exporta alphaMode BLEND aunque el material sea opaco
    (surface_render_method no alcanza): post-proceso del JSON del GLB.
    Reescribe el archivo completo; el chunk BIN queda byte a byte."""
    with open(path, "rb") as f:
        data = f.read()
    clen, ctype = struct.unpack("<II", data[12:20])
    j = json.loads(data[20:20 + clen])
    n = 0
    for m in j.get("materials", []):
        if m.get("name") in names and m.get("alphaMode") == "BLEND":
            m["alphaMode"] = "OPAQUE"
            n += 1
    if n == 0:
        return
    js = json.dumps(j, separators=(",", ":")).encode()
    pad = (4 - len(js) % 4) % 4
    js += b" " * pad
    rest = data[20 + clen:]
    total = 20 + len(js) + len(rest)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, total))
        f.write(struct.pack("<II", len(js), 0x4E4F534A))
        f.write(js)
        f.write(rest)
    log("strip_blend: %d materiales BLEND->OPAQUE" % n)


def main():
    argv = (sys.argv[sys.argv.index("--") + 1:]
            if "--" in sys.argv else sys.argv[1:])
    src, out, preset = argv[0], argv[1], argv[2]
    P = PRESETS[preset]
    meshes = import_glb(src)
    if P.get("drop_substr"):
        meshes = drop_meshes(meshes, P["drop_substr"])
    if P.get("drop_matsubstr"):
        meshes = drop_by_material(meshes, [t.lower() for t in P["drop_matsubstr"]])
    for oname, tris in P.get("expect_tris", {}).items():
        ob = next((o for o in meshes if o.name == oname), None)
        assert ob is not None and len(ob.data.polygons) > 0
    bake_world_transform(meshes)
    ws = P.get("wheel_split")
    if ws and ws.get("cuts"):
        body = next((o for o in meshes if o.name == ws["mesh"]), None)
        if body is None and ws.get("mat_substr"):
            # los nombres Object_N del importador no siempre coinciden con
            # los del glTF (nodos extra): resolver por material unico.
            body = next((o for o in meshes
                         if any(m is not None
                                and ws["mat_substr"].lower() in m.name.lower()
                                for m in o.data.materials)), None)
        assert body is not None, "wheel_split: malla no encontrada"
        wheels = split_wheels(body, ws["cuts"], ws["r_cut"], ws["half_w"],
                              "carpaint_body")
        meshes = meshes + wheels
        meshes = [ob for ob in meshes if len(ob.data.vertices) > 0]
    for ws in P.get("wheel_split_extra", ()):
        body = next((o for o in meshes if o.name == ws["mesh"]), None)
        if body is None and ws.get("mat_substr"):
            body = next((o for o in meshes
                         if any(m is not None
                                and ws["mat_substr"].lower() in m.name.lower()
                                for m in o.data.materials)), None)
        assert body is not None, "wheel_split_extra: malla no encontrada"
        wheels = split_wheels(body, ws["cuts"], ws["r_cut"], ws["half_w"],
                              ws.get("rest_mat", "carpaint_body"),
                              ws.get("prefix", "wheel_cut"))
        meshes = meshes + wheels
        meshes = [ob for ob in meshes if len(ob.data.vertices) > 0]
    oriented_frame(meshes, P["yaw_deg"], P["target_len"])
    if P.get("uniquify"):
        for ob in meshes:
            if ob.data.materials and ob.data.materials[0] is not None:
                ob.data.materials[0] = ob.data.materials[0].copy()
    mm = P["mat_map"]
    if P.get("rules"):
        mm = build_mat_map(meshes, P["rules"], P.get("rules_on", "material"))
    targets = P.get("force_opaque_targets", ())
    if P.get("rules_per_slot"):
        apply_rules_per_slot(meshes, P["rules"], targets)
    else:
        apply_mat_map(meshes, mm, P.get("force_opaque", ()), targets)
    if P.get("strip_pbr"):
        strip_pbr(meshes)
    strip_textures(meshes, P.get("keep_tex", []))
    flat_white_textures(meshes, P.get("ao_bake", []))
    plan = P.get("decimate")
    if P.get("decimate_rules"):
        plan = build_decimate_plan(meshes, P["decimate_rules"])
    if P.get("decimate_mat_rules"):
        plan = build_decimate_plan_mat(meshes, P["decimate_mat_rules"])
    decimate(meshes, plan)
    tris = verify(meshes)
    op_names = set(P.get("force_opaque", ())) | set(targets)
    export(meshes, out, op_names)
    report = {
        "preset": preset, "src": os.path.basename(src),
        "out": os.path.basename(out), "tris": tris,
        "meshes": [{"name": ob.name, "tris": len(ob.data.polygons),
                    "mats": [m.name if m else None for m in ob.data.materials]}
                   for ob in meshes],
    }
    rp = None
    if "--report" in argv:
        rp = argv[argv.index("--report") + 1]
    if rp:
        with open(rp, "w") as f:
            json.dump(report, f, indent=1)
    log("REPORT", json.dumps(report)[:400])


main()

# B6: pulido de ribbon en curvas + niebla/noche (A/B numerico)

Capturas RLSW 960x540 via tools/captura_japon (canales R/B des-swap antes de medir).

## Ribbon en curvas
- Horquilla mas cerrada real: i=1821, r=6.1 m, pos (9787, 3697) -> b6_hair_dia_punto.png
  - linea de borde blanca continua: 9788 px, racha maxima 224 filas consecutivas
  - bandas de emergencia B3 visibles: 446 px rojos en el borde exterior
  - gradiente centro = 8.24 (rectas de referencia: 5.04-5.17; diferencia = estructura
    legitima de curva + bandas, sin patron de z-fighting)
- Punto degenerado de la ruta (r=0.4 m, (11057, 7956)): ribbon coherente
  (asfalto 12.4% de px, lineas presentes, sin huecos) -> b6_kink_dia_punto.png

## Niebla/noche A/B (% px con diff > 8 entre binarios, mismo encuadre)
| pareja A/B | %px diff>8 | brillo medio A -> B |
|---|---|---|
| touge dia 12h vs noche 22h | 27.44 | 98.4 -> 71.0 |
| horquilla dia 12h vs noche 22h | 28.22 | 110.4 -> 62.5 |
| pueblo dia 12h vs noche 22h | 11.48 | 88.5 -> 83.9 (farolas lo compensan) |
| pueblo dia 12h vs lluvia 0.9 | 92.32 | 88.5 -> 31.8 |
| touge dia 12h vs lluvia 0.9 | 20.23 | 98.4 -> 90.1 |

Conclusion: niebla/noche perceptibles en touge y horquilla; en el pueblo la
iluminacion de farolas mantiene el brillo (esperado); la lluvia cierra la
distancia de forma dramatica (92% de px cambian).

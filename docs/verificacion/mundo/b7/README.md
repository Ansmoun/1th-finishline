# B7+: farolas encendidas bajo lluvia diurna (M10 x M12)

Cambio: src/japon.c LampGlowDraw() — el factor de encendido pasa de
`solo nightF` a `onF = max(nightF, 0.55 si s_rainLevel > 0.55)`; el charco
usa onF. Con el frente de lluvia el ambiente se apaga (x0.75 en
JaponSkyPalette) y las farolas se justifican de dia.

## A/B de binarios (mismo encuadre: pueblo 4899,9625, 12 h, lluvia 0.9)
- build nueva (b7_lamp_lluvia_punto.png) vs build con gate antiguo
  solo-noche (b7_oldlamp_punto.png, variante /tmp):
  - 1466 px donde la nueva es >=40 mas calida (R-B>60 y delta R-B>40),
    color medio (110,104,44) = charcos y bulbos calidos de farola
  - repartidos en 148 blobs por toda la calle (farolas del nucleo)
- la diff global (6.0% px>8) esta dominada por la fase de animacion de la
  lluvia (GetTime distinta entre runs), por eso se mide la ganancia calida
- referencia nocturna: noche 22 h seca tiene 1637 px calidos totales

#include "parts.h"
#include "model.h"
#include <stdio.h>

/*
 * Catalogo de piezas. Cada bloque agrupa las piezas reales de los coches
 * de los que salieron los modelos 3D; los coches SR sin identidad real
 * usan piezas genericas coherentes con su carsim de origen.
 *
 * Fuentes: los .car de VDrift de TL2, XS, M3, NS y M7 (curva de par,
 * caja, final drive, sesgo de freno, tamano de neumatico) y los carsim
 * de Stunt Rally con sus stats.xml (traccion, masa, inercia, curva de
 * par, rpm limite).
 */

static const EnginePart kEngines[] = {
    { "4A-GE 1.6L NA",          "Toyota Sprinter Trueno AE86", 149.0f, 130, 7800.0f, 950.0f },
    { "F20C 2.0L VTEC",         "Honda S2000 AP1",             208.0f, 247, 9000.0f, 1000.0f },
    { "S14B23 2.3L",            "BMW M3 E30",                  230.0f, 212, 7200.0f, 850.0f },
    { "RB26DETT 2.6L TT",       "Nissan Skyline R32 GT-R",     353.0f, 276, 8000.0f, 900.0f },
    { "13B-REW 1.3L TT",        "Mazda RX-7 FD3S",             294.0f, 252, 8000.0f, 900.0f },
    { "4G63T 2.0L Turbo MIVEC", "Mitsubishi Lancer Evo IX",    392.0f, 286, 7000.0f, 850.0f },
    { "FA24 2.4L Boxer",        "Subaru BRZ",                  250.0f, 231, 7500.0f, 800.0f },
    { "V8 5.2 Compressor",      "Prototipo SR XZ",             760.0f, 601, 8000.0f, 950.0f },
    { "Electrico 400 kW",       "Prototipo SR V3",             655.0f, 493, 6500.0f, 0.0f },
    { "V8 Biturbo 4.0",         "Prototipo SR SZ",             760.0f, 489, 8000.0f, 950.0f },
    { "Electrico 350 kW",       "Prototipo SR V1",             655.0f, 493, 6500.0f, 0.0f },
    { "V8 Diesel 4.2",          "Prototipo SR S8",             608.0f, 391, 6500.0f, 800.0f },
    { "V6 3.5 Turbo",           "Prototipo SR FN",             578.0f, 380, 6700.0f, 850.0f },
    { "V8 6.2",                 "Prototipo SR LK4",            644.0f, 376, 6300.0f, 750.0f },
    { "1.6L T-GDI Turbo",       "Hyundai i20 Rally",           260.0f, 201, 7000.0f, 900.0f },
    { "V6 3.0 Turbo",           "Prototipo SR Y7",             480.0f, 340, 7200.0f, 880.0f },
    { "F131 V8 3.6",            "Ferrari 360 Modena",          373.0f, 400, 8500.0f, 900.0f },
    { "MZR 2.0L I4",            "Mazda 3",                     167.0f, 150, 6500.0f, 800.0f },
    { "Flat-6 3.6 Biturbo",     "Porsche 911 Turbo (993)",     540.0f, 408, 6000.0f, 800.0f },
    { "Zetec 2.0L I4",          "Ford Focus (2000)",           183.0f, 130, 6000.0f, 800.0f },
    { "RB26DETT 2.6L TT",       "Nissan Skyline R34 GT-R",     392.0f, 276, 8000.0f, 900.0f },
    { "EJ207 2.0L Turbo",       "Subaru Impreza WRX STi",      392.0f, 280, 6700.0f, 900.0f },
    { "3S-GTE 2.0L Turbo",      "Toyota Celica GT-Four",       324.0f, 245, 7200.0f, 850.0f },
};

static const GearboxPart kGearboxes[] = {
    { "T50 5MT",              "Toyota AE86",       "RWD", 5,
      { 3.587f, 2.022f, 1.384f, 1.100f, 0.861f }, 4.40f,  0.00f, 0.86f, 6000.0f },
    { "6MT",                  "Honda S2000",       "RWD", 6,
      { 3.133f, 2.045f, 1.481f, 1.161f, 0.943f, 0.763f }, 4.9528f, 0.00f, 0.86f, 6000.0f },
    { "Getrag 265/5",         "BMW M3 E30",        "RWD", 5,
      { 3.720f, 2.400f, 1.770f, 1.260f, 1.000f }, 3.25f,  0.00f, 0.86f, 6000.0f },
    { "Getrag V160 5MT AWD",  "Skyline GT-R R32",  "AWD", 5,
      { 3.214f, 1.925f, 1.302f, 1.000f, 0.752f }, 4.111f, 0.35f, 0.84f, 7000.0f },
    { "5MT",                  "Mazda RX-7 FD",     "RWD", 5,
      { 3.483f, 2.015f, 1.390f, 1.000f, 0.862f }, 4.10f,  0.00f, 0.86f, 6000.0f },
    { "W5M33 6MT AWD",        "Lancer Evo IX",     "AWD", 6,
      { 2.909f, 1.944f, 1.434f, 1.100f, 0.868f, 0.693f }, 4.54f, 0.35f, 0.84f, 7000.0f },
    { "6MT",                  "Subaru BRZ",        "RWD", 6,
      { 3.626f, 2.188f, 1.541f, 1.213f, 1.000f, 0.767f }, 4.10f, 0.00f, 0.86f, 6000.0f },
    { "Secuencial 6",         "SR XZ",             "AWD", 6,
      { 4.380f, 2.860f, 1.920f, 1.370f, 1.000f, 0.790f }, 5.00f, 0.35f, 0.84f, 7000.0f },
    { "Reduccion unica",      "SR V3",             "AWD", 1,
      { 1.000f }, 3.00f, 0.35f, 0.90f, 7000.0f },
    { "Secuencial 6",         "SR SZ",             "AWD", 6,
      { 4.380f, 2.860f, 1.920f, 1.370f, 1.000f, 0.790f }, 5.00f, 0.35f, 0.84f, 7000.0f },
    { "Reduccion unica",      "SR V1",             "AWD", 1,
      { 1.000f }, 2.40f, 0.35f, 0.90f, 7000.0f },
    { "Automatico 6",         "SR S8",             "AWD", 6,
      { 3.636f, 2.375f, 1.670f, 1.230f, 1.000f, 0.800f }, 4.50f, 0.35f, 0.84f, 7000.0f },
    { "Secuencial 6",         "SR FN",             "AWD", 6,
      { 2.909f, 1.944f, 1.434f, 1.100f, 0.868f, 0.690f }, 4.94f, 0.35f, 0.84f, 7000.0f },
    { "Secuencial 6",         "SR LK4",            "AWD", 6,
      { 3.384f, 1.913f, 1.350f, 1.050f, 0.780f, 0.590f }, 8.40f, 0.35f, 0.84f, 7000.0f },
    { "Secuencial 6",         "Hyundai i20 Rally", "AWD", 6,
      { 3.170f, 2.050f, 1.480f, 1.150f, 0.940f, 0.780f }, 4.30f, 0.35f, 0.84f, 7500.0f },
    { "Manual 6",             "SR Y7",             "RWD", 6,
      { 3.500f, 2.190f, 1.540f, 1.210f, 1.000f, 0.800f }, 3.90f, 0.00f, 0.86f, 7000.0f },
    { "Manual 6",             "Ferrari 360",       "RWD", 6,
      { 3.586f, 2.200f, 1.550f, 1.180f, 0.970f, 0.810f }, 3.44f, 0.00f, 0.86f, 8500.0f },
    { "Manual 5",             "Mazda 3",           "FWD", 5,
      { 3.420f, 2.000f, 1.360f, 1.030f, 0.840f }, 4.06f, 1.00f, 0.86f, 6500.0f },
    { "Manual 6",             "911 Turbo 993",     "AWD", 6,
      { 3.500f, 2.060f, 1.400f, 1.000f, 0.810f, 0.640f }, 3.44f, 0.35f, 0.84f, 6800.0f },
    { "Manual 5",             "Ford Focus",        "FWD", 5,
      { 3.420f, 2.000f, 1.360f, 1.030f, 0.840f }, 4.06f, 1.00f, 0.86f, 6200.0f },
    { "Getrag V160 6MT AWD",  "Skyline R34 GT-R",  "AWD", 6,
      { 3.827f, 2.360f, 1.685f, 1.240f, 1.000f, 0.811f }, 3.545f, 0.35f, 0.84f, 8000.0f },
    { "6MT AWD",              "WRX STi GDB",       "AWD", 6,
      { 3.166f, 2.105f, 1.536f, 1.155f, 0.900f, 0.739f }, 4.444f, 0.35f, 0.84f, 6700.0f },
    { "Manual 5 AWD",         "Celica GT-Four",    "AWD", 5,
      { 3.583f, 2.060f, 1.404f, 1.000f, 0.798f }, 4.285f, 0.35f, 0.84f, 7200.0f },
};

static const ChassisPart kChassis[] = {
    { "Chasis AE86",        "Toyota Sprinter Trueno", 940.0f,  1800.0f, 2.40f, 0.54f, 0.48f, 0.50f, 0.8f, 0.012f, 240.0f, 0.50f },
    { "Chasis AP1",         "Honda S2000",           1250.0f,  2400.0f, 2.40f, 0.50f, 0.44f, 0.58f, 1.0f, 0.012f, 260.0f, 0.50f },
    { "Chasis E30",         "BMW M3 E30",            1200.0f,  2300.0f, 2.56f, 0.51f, 0.47f, 0.55f, 1.0f, 0.012f, 255.0f, 0.50f },
    { "Chasis R32",         "Nissan Skyline GT-R",   1480.0f,  2850.0f, 2.61f, 0.55f, 0.47f, 0.62f, 1.4f, 0.012f, 290.0f, 0.50f },
    { "Chasis FD3S",        "Mazda RX-7",            1270.0f,  2350.0f, 2.43f, 0.50f, 0.42f, 0.58f, 1.2f, 0.012f, 260.0f, 0.50f },
    { "Chasis CT9A",        "Lancer Evo IX",         1410.0f,  2750.0f, 2.62f, 0.55f, 0.46f, 0.60f, 1.6f, 0.012f, 285.0f, 0.50f },
    { "Chasis ZC6",         "Subaru BRZ",            1280.0f,  2450.0f, 2.57f, 0.53f, 0.44f, 0.56f, 0.9f, 0.012f, 265.0f, 0.50f },
    { "Monocasco XZ",       "Prototipo SR",          1434.0f,  2900.0f, 2.65f, 0.52f, 0.44f, 0.66f, 2.0f, 0.012f, 295.0f, 0.50f },
    { "Plataforma EV V3",   "Prototipo SR",          1168.0f,  2500.0f, 2.60f, 0.50f, 0.40f, 0.70f, 1.8f, 0.010f, 280.0f, 0.45f },
    { "Monocasco SZ",       "Prototipo SR",          1284.0f,  2600.0f, 2.55f, 0.53f, 0.44f, 0.64f, 1.6f, 0.012f, 280.0f, 0.50f },
    { "Plataforma EV V1",   "Prototipo SR",           948.0f,  2000.0f, 2.45f, 0.50f, 0.42f, 0.68f, 1.4f, 0.010f, 255.0f, 0.45f },
    { "Chasis S8",          "Prototipo SR",          1336.0f,  2700.0f, 2.70f, 0.52f, 0.46f, 0.62f, 1.2f, 0.012f, 280.0f, 0.50f },
    { "Chasis FN",          "Prototipo SR",          1338.0f,  2650.0f, 2.60f, 0.53f, 0.45f, 0.62f, 1.3f, 0.012f, 275.0f, 0.50f },
    { "Chasis LK4",         "Prototipo SR",          1770.0f,  3600.0f, 2.90f, 0.55f, 0.55f, 0.70f, 1.2f, 0.012f, 330.0f, 0.50f },
    { "Chasis i20",         "Hyundai i20 Rally",     1190.0f,  2350.0f, 2.57f, 0.53f, 0.45f, 0.58f, 1.5f, 0.012f, 260.0f, 0.50f },
    { "Chasis Y7",          "Prototipo SR",          1310.0f,  2500.0f, 2.55f, 0.52f, 0.45f, 0.57f, 1.1f, 0.012f, 270.0f, 0.50f },
    { "Chasis F360",        "Ferrari 360 Modena",    1450.0f,  2700.0f, 2.60f, 0.52f, 0.44f, 0.60f, 1.3f, 0.012f, 300.0f, 0.50f },
    { "Chasis BK",          "Mazda 3",               1240.0f,  2450.0f, 2.64f, 0.53f, 0.47f, 0.56f, 0.9f, 0.012f, 250.0f, 0.50f },
    { "Chasis 993",         "Porsche 911 Turbo",     1460.0f,  2750.0f, 2.72f, 0.54f, 0.46f, 0.60f, 1.3f, 0.012f, 285.0f, 0.50f },
    { "Chasis Focus",       "Ford Focus Mk1",        1180.0f,  2350.0f, 2.62f, 0.53f, 0.46f, 0.55f, 0.9f, 0.012f, 250.0f, 0.50f },
    { "Chasis BNR34",       "Skyline GT-R R34",      1560.0f,  2900.0f, 2.66f, 0.55f, 0.47f, 0.62f, 1.5f, 0.012f, 290.0f, 0.50f },
    { "Chasis GDB",         "Impreza WRX STi",       1440.0f,  2750.0f, 2.53f, 0.54f, 0.46f, 0.60f, 1.5f, 0.012f, 280.0f, 0.50f },
    { "Chasis ST185",       "Celica GT-Four",        1380.0f,  2650.0f, 2.54f, 0.53f, 0.46f, 0.59f, 1.3f, 0.012f, 270.0f, 0.50f },
};

static const TirePart kTires[] = {
    { "Touring 185/60 R14",    "AE86",        12.0f, 1.25f, 1.55f, -0.33f, -0.06f, 0.289f },
    { "Potenza RE050 215/45",  "S2000 AP1",   12.0f, 1.25f, 1.72f, -0.33f, -0.06f, 0.313f },
    { "Sport 205/55 R15",      "M3 E30",      12.0f, 1.25f, 1.66f, -0.33f, -0.06f, 0.303f },
    { "Sport 225/50 R17",      "R32 GT-R",    12.0f, 1.25f, 1.70f, -0.33f, -0.06f, 0.328f },
    { "Sport 225/50 R16",      "RX-7 FD",     12.0f, 1.25f, 1.68f, -0.33f, -0.06f, 0.316f },
    { "Advan Sport 235/45",    "Evo IX",      12.0f, 1.25f, 1.80f, -0.33f, -0.06f, 0.324f },
    { "Eco 215/45 R17",        "BRZ",         12.0f, 1.25f, 1.62f, -0.33f, -0.06f, 0.313f },
    { "Slick 285/30 R19",      "SR XZ",       12.0f, 1.25f, 1.82f, -0.33f, -0.06f, 0.335f },
    { "Bajo consumo 225/45",   "SR V3",       12.0f, 1.25f, 1.60f, -0.33f, -0.06f, 0.330f },
    { "Slick 275/35 R18",      "SR SZ",       12.0f, 1.25f, 1.76f, -0.33f, -0.06f, 0.330f },
    { "Bajo consumo 225/40",   "SR V1",       12.0f, 1.25f, 1.60f, -0.33f, -0.06f, 0.320f },
    { "Mixto 245/45 R18",      "SR S8",       12.0f, 1.25f, 1.65f, -0.33f, -0.06f, 0.340f },
    { "Sport 245/40 R18",      "SR FN",       12.0f, 1.25f, 1.70f, -0.33f, -0.06f, 0.330f },
    { "Muscle 275/40 R19",     "SR LK4",      12.0f, 1.25f, 1.65f, -0.33f, -0.06f, 0.400f },
    { "Rally 205/65 R15",      "i20 Rally",   12.0f, 1.25f, 1.62f, -0.33f, -0.06f, 0.330f },
    { "Sport 235/40 R18",      "SR Y7",       12.0f, 1.25f, 1.74f, -0.33f, -0.06f, 0.325f },
    { "Sport 235/40 R18",      "360 Modena",  12.0f, 1.25f, 1.76f, -0.33f, -0.06f, 0.330f },
    { "Eco 205/55 R16",        "Mazda 3",     12.0f, 1.25f, 1.62f, -0.33f, -0.06f, 0.316f },
    { "Sport 265/40 R18",      "911 Turbo",   12.0f, 1.25f, 1.78f, -0.33f, -0.06f, 0.335f },
    { "Touring 195/60 R15",    "Focus Mk1",   12.0f, 1.25f, 1.58f, -0.33f, -0.06f, 0.313f },
    { "Sport 245/40 R18",      "R34 GT-R",    12.0f, 1.25f, 1.72f, -0.33f, -0.06f, 0.330f },
    { "Rally 225/45 R17",      "WRX STi",     12.0f, 1.25f, 1.66f, -0.33f, -0.06f, 0.320f },
    { "Rally 215/45 R16",      "Celica GF",   12.0f, 1.25f, 1.64f, -0.33f, -0.06f, 0.310f },
};

static const BrakePart kBrakes[] = {
    { "Discos ventilados",       11000.0f, 0.61f, 6000.0f, 0.32f },
    { "Discos ventilados",       14000.0f, 0.57f, 6500.0f, 0.32f },
    { "Discos ventilados",       13500.0f, 0.61f, 6500.0f, 0.32f },
    { "Brembo GT-R",             16500.0f, 0.60f, 7000.0f, 0.30f },
    { "Discos ventilados",       15000.0f, 0.60f, 6500.0f, 0.32f },
    { "Brembo Racing",           17000.0f, 0.60f, 7000.0f, 0.30f },
    { "Discos ventilados",       12500.0f, 0.62f, 6000.0f, 0.32f },
    { "Ceramicos competicion",   18000.0f, 0.58f, 7000.0f, 0.30f },
    { "Regenerativos + disco",   13000.0f, 0.60f, 6500.0f, 0.30f },
    { "Ceramicos competicion",   16000.0f, 0.58f, 7000.0f, 0.30f },
    { "Regenerativos + disco",   11000.0f, 0.60f, 6000.0f, 0.30f },
    { "Discos sobredimensionados", 16000.0f, 0.60f, 7000.0f, 0.30f },
    { "Discos sobredimensionados", 16000.0f, 0.60f, 7000.0f, 0.30f },
    { "Tambores reforzados",     20000.0f, 0.60f, 7500.0f, 0.30f },
};

static const SteeringPart kSteering[] = {
    { "Direccion 4.0 vueltas",  0.62f, 3.9f, 0.015f },
    { "Direccion rapida",       0.62f, 3.7f, 0.015f },
    { "Direccion 3.5 vueltas",  0.62f, 3.7f, 0.015f },
    { "Direccion asistida",     0.60f, 3.5f, 0.015f },
    { "Direccion rapida",       0.62f, 3.7f, 0.015f },
    { "Direccion asistida",     0.60f, 3.5f, 0.015f },
    { "Direccion electrica",    0.62f, 3.7f, 0.015f },
    { "Direccion competicion",  0.58f, 3.5f, 0.014f },
    { "Drive-by-wire",          0.60f, 3.6f, 0.014f },
    { "Direccion competicion",  0.58f, 3.5f, 0.014f },
    { "Drive-by-wire",          0.62f, 3.8f, 0.014f },
    { "Direccion asistida",     0.60f, 3.4f, 0.015f },
    { "Direccion asistida",     0.60f, 3.4f, 0.015f },
    { "Direccion camioneta",    0.55f, 3.2f, 0.015f },
};

/*
 * Cada coche = una pieza de cada categoria. El indice debe coincidir
 * con g_modelPaths de model.c:
 *  0 evo9 | 1 brz | 2 sr_xz | 3 sr_sz | 4 sr_s8 | 5 sr_fn | 6 sr_lk4
 *  7 sr_hi | 8 sr_y7 | 9 sr_360 | 10 sr_3S | 11 sr_CT | 12 sr_FM
 *  13 sr_N1 | 14 sr_S1 | 15 sr_TC6
 */
static const CarBuild kBuilds[MODEL_COUNT] = {
    { 5,  5,  5,  5,  5,  1  },
    { 6,  6,  6,  6,  6,  3  },
    { 7,  7,  7,  7,  7,  4  },
    { 9,  9,  9,  9,  9,  3  },
    { 11, 11, 11, 11, 11, 8  },
    { 12, 12, 12, 12, 12, 4  },
    { 13, 13, 13, 13, 13, 8  },
    { 14, 14, 14, 14, 8,  3  },
    { 15, 15, 15, 15, 11, 1  },
    { 16, 16, 16, 16, 1,  5  },
    { 17, 17, 17, 17, 2,  0  },
    { 18, 18, 18, 18, 3,  3  },
    { 19, 19, 19, 19, 4,  2  },
    { 20, 20, 20, 20, 4,  5  },
    { 21, 21, 21, 21, 4,  5  },
    { 22, 22, 22, 22, 4,  3  },
};

#define NELEMS(a) ((int)(sizeof(a) / sizeof((a)[0])))

const CarBuild *PartsBuildFor(int carIndex)
{
    if (carIndex < 0 || carIndex >= MODEL_COUNT) return NULL;
    return &kBuilds[carIndex];
}

void PartsCompose(CarSpec *out, const CarBuild *b)
{
    const EnginePart   *en = &kEngines[b->engine];
    const GearboxPart  *gb = &kGearboxes[b->gearbox];
    const ChassisPart  *ch = &kChassis[b->chassis];
    const TirePart     *ti = &kTires[b->tire];
    const BrakePart    *br = &kBrakes[b->brake];
    const SteeringPart *st = &kSteering[b->steering];

    *out = (CarSpec){0};

    out->mass = ch->mass;
    out->inertia = ch->inertia;
    out->wheelBase = ch->wheelBase;
    out->cgFrontRatio = ch->cgFrontRatio;
    out->cgHeight = ch->cgHeight;
    out->dragCoef = ch->dragCoef;
    out->downforce = ch->downforce;
    out->rollResist = ch->rollResist;
    out->yawDamping = ch->yawDamping;
    out->yawFriction = ch->yawFriction;

    out->maxTorque = en->maxTorque;
    /* Freno motor (queja admin 2026-12-12): ~7.5% del par maximo al
       ciguenal; crece con el RPM y se multiplica por la relacion de marcha
       en CarPhysicsStep (mas fuerte en marchas cortas, como en la realidad) */
    out->engineBrake = 0.075f * en->maxTorque;
    out->redline = en->redline;
    out->idle = en->idle;

    out->gearCount = gb->gearCount;
    for (int i = 0; i < gb->gearCount && i < CAR_MAX_GEARS; i++)
        out->gears[i] = gb->gears[i];
    out->finalDrive = gb->finalDrive;
    out->driveBias = gb->driveBias;
    out->driveEff = gb->driveEff;
    out->reverseForce = gb->reverseForce;

    out->tireB = ti->b;
    out->tireC = ti->c;
    out->tireD = ti->d;
    out->tireE = ti->e;
    out->loadSens = ti->loadSens;
    out->wheelRadius = ti->wheelRadius;

    out->brakeForce = br->brakeForce;
    out->brakeBias = br->brakeBias;
    out->handbrakeForce = br->handbrakeForce;
    out->handbrakeGrip = br->handbrakeGrip;

    out->maxSteer = st->maxSteer;
    out->steerRate = st->steerRate;
    out->steerSpeedFall = st->steerSpeedFall;

    out->shiftUp = 0.95f;
    out->shiftDown = 0.43f;
    out->nitroBoost = 1.5f;
    out->nitroDrain = 30.0f;
}

int PartsPowerHp(const CarBuild *b)
{
    if (!b || b->engine < 0 || b->engine >= NELEMS(kEngines)) return 0;
    return kEngines[b->engine].powerHp;
}

float PartsMassKg(const CarBuild *b)
{
    if (!b || b->chassis < 0 || b->chassis >= NELEMS(kChassis)) return 0.0f;
    return kChassis[b->chassis].mass;
}

const char *PartsLayout(const CarBuild *b)
{
    if (!b || b->gearbox < 0 || b->gearbox >= NELEMS(kGearboxes)) return "?";
    return kGearboxes[b->gearbox].layout;
}

const char *PartsEngineName(int carIndex)
{
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->engine >= NELEMS(kEngines)) return "?";
    return kEngines[b->engine].name;
}

const char *PartsEngineDesc(int carIndex)
{
    static char buf[96];
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->engine >= NELEMS(kEngines)) return "?";
    snprintf(buf, sizeof(buf), "%d CV  -  %d rpm limite",
             kEngines[b->engine].powerHp, (int)kEngines[b->engine].redline);
    return buf;
}

const char *PartsGearboxName(int carIndex)
{
    static char buf[96];
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->gearbox >= NELEMS(kGearboxes)) return "?";
    const GearboxPart *g = &kGearboxes[b->gearbox];
    if (g->gearCount > 1)
        snprintf(buf, sizeof(buf), "%s %dV  -  %s", g->name, g->gearCount, g->layout);
    else
        snprintf(buf, sizeof(buf), "%s  -  %s", g->name, g->layout);
    return buf;
}

const char *PartsChassisName(int carIndex)
{
    static char buf[96];
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->chassis >= NELEMS(kChassis)) return "?";
    snprintf(buf, sizeof(buf), "%s  -  %d kg", kChassis[b->chassis].name,
             (int)kChassis[b->chassis].mass);
    return buf;
}

const char *PartsTireName(int carIndex)
{
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->tire >= NELEMS(kTires)) return "?";
    return kTires[b->tire].name;
}

const char *PartsBrakeName(int carIndex)
{
    const CarBuild *b = PartsBuildFor(carIndex);
    if (!b || b->brake >= NELEMS(kBrakes)) return "?";
    return kBrakes[b->brake].name;
}

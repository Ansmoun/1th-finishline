/* E2: verificacion del fix de Z-fighting de rines. Por coche: ruedas
 * originales (caras axiales del GLB) vs ruedas con rin procedural
 * aplicado por la ruta real (TuningCycleWheels hasta un set de rin).
 * Criterio: en el mesh horneado con rin, quedan 0 caras axiales
 * (|normal geometrica|>0.85 con centroide dentro del neumatico), es
 * decir, ninguna geometria coplanar con el rin procedural.
 * Uso: ./rim_zprobe [indiceDeCoche|-1 todos]
 */
#include "raylib.h"
#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

extern int TuningWheelSetCount(void);

static int AxialFaces(const Mesh *m, float *outRMax)
{
    if (!m || !m->vertices || m->vertexCount < 9) return 0;
    float xmin=1e9f,xmax=-1e9f,ymin=1e9f,ymax=-1e9f,zmin=1e9f,zmax=-1e9f;
    for (int v = 0; v < m->vertexCount; v++) {
        float x=m->vertices[v*3+0], y=m->vertices[v*3+1], z=m->vertices[v*3+2];
        if(x<xmin) xmin=x;
        if(x>xmax) xmax=x;
        if(y<ymin) ymin=y;
        if(y>ymax) ymax=y;
        if(z<zmin) zmin=z;
        if(z>zmax) zmax=z;
    }
    float band=0.06f*(xmax-xmin);
    if (xmax-xmin<=0.0f) return 0;
    int tris = (m->indices!=NULL)?m->triangleCount:m->vertexCount/3;
    int count=0; *outRMax=0.0f;
    for (int t=0;t<tris;t++){
        unsigned short i0,i1,i2;
        if(m->indices!=NULL){i0=m->indices[t*3];i1=m->indices[t*3+1];i2=m->indices[t*3+2];}
        else {i0=t*3;i1=t*3+1;i2=t*3+2;}
        float ax=m->vertices[i0*3],ay=m->vertices[i0*3+1],az=m->vertices[i0*3+2];
        float bx=m->vertices[i1*3],by=m->vertices[i1*3+1],bz=m->vertices[i1*3+2];
        float cx=m->vertices[i2*3],cy2=m->vertices[i2*3+1],cz2=m->vertices[i2*3+2];
        float ux=bx-ax,uy=by-ay,uz=bz-az, vx=cx-ax,vy=cy2-ay,vz=cz2-az;
        float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(len<1e-9f||fabsf(nx)<=0.85f*len) continue;
        float mx=(ax+bx+cx)/3.0f;
        if(fabsf(mx-xmax)<band||fabsf(mx-xmin)<band){ count++; *outRMax=fabsf(mx-xmax)<fabsf(mx-xmin)?fabsf(mx-xmax):fabsf(mx-xmin); }
    }
    return count;
}

int main(int argc, char **argv)
{
    SetTraceLogLevel(LOG_ERROR);
    setvbuf(stdout, NULL, _IONBF, 0);
    InitWindow(64,64,"rim_zprobe");
    int only=(argc>1)?atoi(argv[1]):-1;
    ModelSlot *slots=calloc(MODEL_COUNT,sizeof(ModelSlot));
    ModelInitSlots(slots);
    int totalBad=0;
    for(int i=0;i<MODEL_COUNT;i++){
        if(only>=0&&i!=only) continue;
        ModelSlot *sl=&slots[i];
        if(!ModelTryLoadRel(ModelPathOf(i),&sl->model)) continue;
        sl->loaded=true;
        ModelSplitWheels(sl);
        if(!sl->hasWheels) continue;
        /* ciclo hasta el PRIMER set de rin procedural (set 9 =
         * TUNING_WHEELSET_COUNT+1): ahi BakeWheel(stripRim=true) debio
         * descartar las caras axiales del GLB. El 1er ciclo tambien guarda
         * wheelOrig por la ruta real (antes se media antes de ciclar y
         * daba 0/NULL). El mesh[1] (rin procedural) es axial por diseno:
         * solo se cuenta el neumatico (mesh[0]). */
        for(int s=0;s<TUNING_WHEELSET_COUNT+1;s++) TuningCycleWheels(sl);
        int antesTotal=0, despuesTotal=0;
        for(int k=0;k<sl->wheelCount;k++){
            if(!sl->wheelOrig[k].meshes) continue;
            float rmax=0; antesTotal+=AxialFaces(&sl->wheelOrig[k].meshes[0],&rmax);
        }
        for(int k=0;k<sl->wheelCount;k++){
            if(!sl->wheelM[k].meshes) continue;
            /* solo se exige 0 coplanares donde el rin se aplico (2 meshes);
               piezas finas sin rin (caliper, sub-mallas) no pelean plano */
            if(sl->wheelM[k].meshCount<2) continue;
            float rmax=0;
            int n=AxialFaces(&sl->wheelM[k].meshes[0],&rmax);
            despuesTotal+=n;
        }
        bool ok=(despuesTotal==0);
        if(!ok) totalBad++;
        printf("%s coche %d: caras axiales antes=%d despues(con rin)=%d %s\n",
               ModelPathOf(i), i, antesTotal, despuesTotal, ok?"OK":"FALLO");
    }
    printf(totalBad==0?"ZFIX OK: 0 caras coplanares en todos los coches\n"
                       :"ZFIX FALLO: %d coches con caras coplanares\n", totalBad);
    CloseWindow();
    return totalBad;
}

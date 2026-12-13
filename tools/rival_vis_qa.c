/* Guardian CI queja admin 2026-12-12 "el coche rival es completamente
 * invisible salvo un cuadro luminoso": causa medida fue slot->tint con
 * alpha 0 (memset) en RivalCarStart. Este test renderiza el modulo real
 * (RivalCarStart/Reset/Draw) desde atras y desde el lado y exige >=3000
 * pixeles no-cielo en ambas vistas (la causa fue slot->tint con alpha 0;
 * si alguien reintroduce el memset sin tinte, aqui salta). */
#include "raylib.h"
#include "track.h"
#include "rival.h"
#include "rival_car.h"
#include "track_model.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int NonSky(Color *px,int w,int h){
    int n=0;
    for(int i=0;i<w*h;i++){
        Color p=px[i];
        if(!(abs(p.r-90)<14&&abs(p.g-140)<14&&abs(p.b-200)<14)) n++;
    }
    return n;
}
static int ShotAt(Vector3 rp,float yaw,const char *tag){
    char path[64]; snprintf(path,sizeof(path),"/tmp/rival_%s.png",tag);
    BeginDrawing(); ClearBackground((Color){90,140,200,255});
    Camera3D cam={0};
    float fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);
    cam.position=(Vector3){rp.x-fx*7.0f+rx*3.0f,rp.y+2.5f,rp.z-fz*7.0f+rz*3.0f};
    cam.target=(Vector3){rp.x,rp.y+0.8f,rp.z};
    cam.up=(Vector3){0,1,0}; cam.fovy=50.0f;
    BeginMode3D(cam);
    RivalCarDraw();
    EndMode3D(); EndDrawing();
    TakeScreenshot(path);
    Image im=LoadImage(path);
    if(im.data==NULL){printf("%s: sin captura\n",tag);return -1;}
    ImageFlipVertical(&im);
    Color *px=LoadImageColors(im);
    int n=NonSky(px,im.width,im.height);
    UnloadImageColors(px); UnloadImage(im);
    return n;
}
int main(void){
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(640,480,"re");
    TrackSelect(0);
    RivalDef rv; memset(&rv,0,sizeof(rv));
    snprintf(rv.nombre,sizeof(rv.nombre),"Rin Akatsuki");
    snprintf(rv.coche,sizeof(rv.coche),"assets/cars/r34_toon.glb");
    rv.ritmo=1.0f;
    if(!RivalCarStart(&rv)){printf("FAIL: RivalCarStart\n");return 1;}
    RivalCarReset();
    const RivalCarState *rc=RivalCarGet();
    int a=ShotAt(rc->pos,rc->yaw,"atras");
    int b=ShotAt(rc->pos,rc->yaw+1.5708f,"lado");
    printf("pixeles no-cielo: atras=%d lado=%d (umbral 3000)\n",a,b);
    int fails=0;
    if(a<3000){printf("FAIL: rival invisible de atras\n");fails++;}
    if(b<3000){printf("FAIL: rival invisible de lado\n");fails++;}
    remove("/tmp/rival_atras.png");
    remove("/tmp/rival_lado.png");
    CloseWindow();
    return fails?1:0;
    RivalCarUnload();
    TrackModelUnload();
    return 0;
}

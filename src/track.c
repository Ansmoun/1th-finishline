#include "track.h"
#include "track_model.h"
#include "world.h"
#include "japon.h"
#include "raylib.h"

typedef struct {
    const char *name;
    int glbIdx;
} TrackDef;

static const TrackDef kTracks[] = {
    { "Alpina 1 (TORCS)", 1 },
    { "Alpina 2 (TORCS)", 2 },
    { "Mundo (prototipo)", 0 },
    { "Japon (Akagi)", -1 },
};
#define TRACK_N ((int)(sizeof(kTracks) / sizeof(kTracks[0])))

static int s_cur = 0;
static int s_buildSerial = 0;

static bool IsWorldTrack(void)
{
    return kTracks[s_cur].glbIdx == 0;
}

static bool IsJaponTrack(void)
{
    return kTracks[s_cur].glbIdx < 0;
}

bool TrackIsModelTrack(void)
{
    return kTracks[s_cur].glbIdx > 0;
}

float TrackStartYaw(void)
{
    if (IsWorldTrack()) return WorldStartYaw();
    if (IsJaponTrack()) return JaponStartYaw();
    return TrackModelStartYaw();
}

void TrackBuild(void)
{
    TrackUnload();
    if (IsWorldTrack()) {
        if (WorldBuild()) s_buildSerial++;
        return;
    }
    if (IsJaponTrack()) {
        if (JaponBuild()) s_buildSerial++;
        return;
    }
    if (TrackModelBuild(kTracks[s_cur].glbIdx - 1))
        s_buildSerial++;
}

void TrackDraw(void)
{
    if (IsWorldTrack()) {
        WorldDraw();
        return;
    }
    if (IsJaponTrack()) {
        JaponDraw();
        return;
    }
    TrackModelDraw();
}

void TrackUnload(void)
{
    if (IsWorldTrack()) WorldUnload();
    if (IsJaponTrack()) JaponUnload();
    TrackModelUnload();
}

float TrackHeightAt(float x, float z)
{
    if (IsWorldTrack()) return WorldHeightAt(x, z);
    if (IsJaponTrack()) return JaponHeightAt(x, z);
    return TrackModelHeightAt(x, z);
}

void TrackSlopeAt(float x, float z, float *sX, float *sZ)
{
    if (IsWorldTrack()) {
        WorldSlopeAt(x, z, sX, sZ);
        return;
    }
    if (IsJaponTrack()) {
        JaponSlopeAt(x, z, sX, sZ);
        return;
    }
    TrackModelSlopeAt(x, z, sX, sZ);
}

bool TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (IsWorldTrack()) return WorldWallHit(pos, radius, normal, pen);
    if (IsJaponTrack()) return JaponWallHit(pos, radius, normal, pen);
    return TrackModelWallHit(pos, radius, normal, pen);
}

void TrackSkidMark(float x, float z, float strength)
{
    if (IsJaponTrack()) JaponSkidAdd(x, z, strength);
}

void TrackDustPuff(float x, float z)
{
    if (IsJaponTrack()) JaponDustAdd(x, z);
}

void TrackSetListener(Vector3 pos)
{
    if (IsWorldTrack()) WorldSetListener(pos);
    if (IsJaponTrack()) JaponSetListener(pos);
}

bool TrackOnRoad(float x, float z)
{
    if (IsWorldTrack()) return WorldOnRoad(x, z);
    if (IsJaponTrack()) return JaponOnRoad(x, z);
    return TrackModelOnRoad(x, z);
}

Vector3 TrackStartPos(void)
{
    if (IsWorldTrack()) return WorldStartPos();
    if (IsJaponTrack()) return JaponStartPos();
    return TrackModelStartPos();
}

bool TrackIsJaponTrack(void)
{
    return IsJaponTrack();
}

Vector3 TrackRespawnNearest(float x, float z, float *yawOut)
{
    if (IsJaponTrack()) return JaponRespawnNearest(x, z, yawOut);
    if (yawOut) *yawOut = TrackStartYaw();
    return TrackStartPos();
}

int TrackCount(void)
{
    return TRACK_N;
}

int TrackCurrent(void)
{
    return s_cur;
}

const char *TrackName(int idx)
{
    if (idx < 0 || idx >= TRACK_N) return "?";
    return kTracks[idx].name;
}

void TrackSelect(int idx)
{
    if (idx < 0) idx = 0;
    if (idx >= TRACK_N) idx = TRACK_N - 1;
    if (idx == s_cur && TrackModelActive()) return;
    s_cur = idx;
    TrackBuild();
}

int TrackBuildSerial(void)
{
    return s_buildSerial;
}

int TrackSampleCount(void)
{
    return 0;
}

Vector3 TrackSamplePoint(int i)
{
    (void)i;
    return (Vector3){ 0.0f, 0.0f, 0.0f };
}

float TrackHalfWidth(void)
{
    return 0.0f;
}

float TrackProgressAt(float x, float z, float *distOut)
{
    if (IsJaponTrack()) return JaponProgressAt(x, z, distOut);
    return TrackModelProgressAt(x, z, distOut);
}

void TrackProgressReset(void)
{
    if (IsJaponTrack()) {
        JaponProgressReset();
        return;
    }
    TrackModelProgressReset();
}

float TrackLapLength(void)
{
    if (IsJaponTrack()) return JaponRoadLength();
    return TrackModelLapLength();
}

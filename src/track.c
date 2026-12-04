#include "track.h"
#include "track_model.h"
#include "world.h"
#include "raylib.h"

typedef struct {
    const char *name;
    int glbIdx;
} TrackDef;

static const TrackDef kTracks[] = {
    { "Alpina 1 (TORCS)", 1 },
    { "Alpina 2 (TORCS)", 2 },
    { "Ciudad Street 1 (TORCS)", 3 },
    { "E-Road (TORCS)", 4 },
    { "Aalborg (TORCS)", 5 },
    { "Ole Road 1 (TORCS)", 6 },
    { "G-Track 3 (TORCS)", 7 },
    { "Corkscrew (TORCS)", 8 },
    { "Wheel 1 (TORCS)", 9 },
    { "Mundo (prototipo)", 0 },
};
#define TRACK_N ((int)(sizeof(kTracks) / sizeof(kTracks[0])))

static int s_cur = 0;
static int s_buildSerial = 0;

static bool IsWorldTrack(void)
{
    return kTracks[s_cur].glbIdx == 0;
}

bool TrackIsModelTrack(void)
{
    return kTracks[s_cur].glbIdx > 0;
}

float TrackStartYaw(void)
{
    if (IsWorldTrack()) return WorldStartYaw();
    return TrackModelStartYaw();
}

void TrackBuild(void)
{
    TrackUnload();
    if (IsWorldTrack()) {
        if (WorldBuild()) s_buildSerial++;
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
    TrackModelDraw();
}

void TrackUnload(void)
{
    if (IsWorldTrack()) WorldUnload();
    TrackModelUnload();
}

float TrackHeightAt(float x, float z)
{
    if (IsWorldTrack()) return WorldHeightAt(x, z);
    return TrackModelHeightAt(x, z);
}

void TrackSlopeAt(float x, float z, float *sX, float *sZ)
{
    if (IsWorldTrack()) {
        WorldSlopeAt(x, z, sX, sZ);
        return;
    }
    TrackModelSlopeAt(x, z, sX, sZ);
}

bool TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (IsWorldTrack()) return WorldWallHit(pos, radius, normal, pen);
    return TrackModelWallHit(pos, radius, normal, pen);
}

void TrackSetListener(Vector3 pos)
{
    if (IsWorldTrack()) WorldSetListener(pos);
}

bool TrackOnRoad(float x, float z)
{
    if (IsWorldTrack()) return WorldOnRoad(x, z);
    return TrackModelOnRoad(x, z);
}

Vector3 TrackStartPos(void)
{
    if (IsWorldTrack()) return WorldStartPos();
    return TrackModelStartPos();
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
    return TrackModelProgressAt(x, z, distOut);
}

void TrackProgressReset(void)
{
    TrackModelProgressReset();
}

float TrackLapLength(void)
{
    return TrackModelLapLength();
}

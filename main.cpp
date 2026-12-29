// 2-Player 3D F1 Racing - C++ / raylib
// P1: W A S D P2: Arrow keys R: restart ESC: quit
#pragma comment(lib, "raylib.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <vector>
// ---------------- Settings (tweak these!) ----------------
static const int SCREEN_W = 1280;
static const int SCREEN_H = 720;
static const int TOTAL_LAPS = 3;
static const int TRACK_N = 400; // number of samples around the track
static const float TRACK_SCALE = 1.5f; // make the whole circuit bigger/smaller
static const float HALF_W = 11.0f; // half track width
static const float RUNOFF = 14.0f; // grass between track edge and wall
static const float MAX_FWD = 95.0f; // top speed (95 * 3.6 = ~342 km/h)
static const float MAX_REV = -18.0f;
static const float OFF_MAX = 30.0f; // max speed on grass
static const float ACCEL = 46.0f;
static const float BRAKE = 85.0f;
// ---------------- Track data ----------------
struct TrackPt { Vector3 c, t, n; }; // centre, tangent, left normal
static std::vector<TrackPt> g_track;
static std::vector<Vector3> g_trees;
static float g_minX, g_maxX, g_minZ, g_maxZ;
static Vector3 TP(int i, float lat, float y) {
const TrackPt& p = g_track[((i % TRACK_N) + TRACK_N) % TRACK_N];
return { p.c.x + p.n.x * lat, y, p.c.z + p.n.z * lat };
}
static void BuildTrack() {
// Control points of the circuit: long main straight, hairpin-ish turns,
// a chicane and a flowing back section (inspired by classic F1 tracks).
static const Vector2 CP[] = {
{ -120, 0 }, { 0, 0 }, { 120, 0 }, // main straight
{ 190, 5 }, { 235, 45 }, { 240, 105 }, // turn 1-2
{ 205, 145 }, { 150, 150 }, // turn 3
{ 110, 115 }, { 75, 145 }, { 30, 185 }, // chicane
{ -30, 195 }, { -90, 175 }, { -130, 130 }, // sweepers
{ -180, 125 }, { -225, 85 }, { -240, 30 }, // long left-hander
{ -205, -15 }, { -165, -15 } // final corner
};
const int M = (int)(sizeof(CP) / sizeof(CP[0]));
const int PER = 40;
// Catmull-Rom spline through the control points
std::vector<Vector3> dense;
dense.reserve(M * PER);
for (int i = 0; i < M; i++) {
Vector2 p0 = CP[(i - 1 + M) % M], p1 = CP[i], p2 = CP[(i + 1) % M], p3 = CP[(i + 2) % M];
for (int s = 0; s < PER; s++) {
float t = (float)s / PER, t2 = t * t, t3 = t2 * t;
float x = 0.5f * ((2 * p1.x) + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3);
float z = 0.5f * ((2 * p1.y) + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3);
dense.push_back({ x * TRACK_SCALE, 0.0f, z * TRACK_SCALE });
}
}
// Resample so samples are evenly spaced along the track
int D = (int)dense.size();
std::vector<float> cum(D + 1, 0.0f);
for (int i = 1; i <= D; i++) cum[i] = cum[i - 1] + Vector3Distance(dense[i - 1], dense[i % D]);
float total = cum[D];
g_track.assign(TRACK_N, TrackPt{});
int j = 0;
for (int k = 0; k < TRACK_N; k++) {
float target = total * k / TRACK_N;
while (j < D - 1 && cum[j + 1] <= target) j++;
float seg = cum[j + 1] - cum[j];
float f = seg > 0 ? (target - cum[j]) / seg : 0.0f;
g_track[k].c = Vector3Lerp(dense[j], dense[(j + 1) % D], f);
}
for (int k = 0; k < TRACK_N; k++) {
Vector3 a = g_track[(k - 1 + TRACK_N) % TRACK_N].c;
Vector3 b = g_track[(k + 1) % TRACK_N].c;
Vector3 t = Vector3Normalize(Vector3Subtract(b, a));
g_track[k].t = t;
g_track[k].n = { t.z, 0.0f, -t.x }; // left of travel direction
}
g_minX = g_minZ = 1e9f; g_maxX = g_maxZ = -1e9f;
for (const TrackPt& p : g_track) {
g_minX = fminf(g_minX, p.c.x); g_maxX = fmaxf(g_maxX, p.c.x);
g_minZ = fminf(g_minZ, p.c.z); g_maxZ = fmaxf(g_maxZ, p.c.z);
}
// Scenery: trees outside the walls
float clear = HALF_W + RUNOFF + 4.0f;
for (int i = 0; i < TRACK_N; i += 5) {
for (int side = -1; side <= 1; side += 2) {
float lat = side * (HALF_W + RUNOFF + 5.0f + (float)((i * 7 + side * 3 + 100) % 22));
Vector3 p = TP(i, lat, 0.0f);
bool ok = Vector3Distance(p, g_track[0].c) > 90.0f;
for (int k = 0; ok && k < TRACK_N; k += 2) {
float dx = p.x - g_track[k].c.x, dz = p.z - g_track[k].c.z;
if (dx * dx + dz * dz < clear * clear) ok = false;
}
if (ok) g_trees.push_back(p);
}
}
}
static int NearestIdx(Vector3 p, int hint, float* outDist) {
const int WINDOW = 40;
int best = hint;
float bd = 1e30f;
for (int o = -WINDOW; o <= WINDOW; o++) {
int i = (((hint + o) % TRACK_N) + TRACK_N) % TRACK_N;
float dx = p.x - g_track[i].c.x, dz = p.z - g_track[i].c.z;
float d = dx * dx + dz * dz;
if (d < bd) { bd = d; best = i; }
}
if (outDist) *outDist = sqrtf(bd);
return best;
}
// ---------------- Car ----------------
struct Car {
Vector3 pos;
float heading; // 0 = facing +Z, positive = turning left
float speed;
float steer; // smoothed steering input -1..1
Color color;
int idx, lastIdx;
float progress; // in track samples
int lap;
bool finished;
double finishTime;
double lapStart, lastLap, bestLap;
};
static void PlaceCar(Car& c, int idx, float lateral, Color color) {
c = Car{};
const TrackPt& p = g_track[idx];
c.pos = { p.c.x + p.n.x * lateral, 0.0f, p.c.z + p.n.z * lateral };
c.heading = atan2f(p.t.x, p.t.z);
c.color = color;
c.idx = c.lastIdx = idx;
c.progress = (float)(idx - TRACK_N); // starting grid is just behind the line
}
static void ResetCars(Car cars[2], double raceStart) {
PlaceCar(cars[0], TRACK_N - 4, 4.0f, Color{ 225, 20, 30, 255 }); // red
PlaceCar(cars[1], TRACK_N - 9, -4.0f, Color{ 20, 90, 230, 255 }); // blue
cars[0].lapStart = cars[1].lapStart = raceStart;
}
static void UpdateCar(Car& c, bool up, bool down, bool left, bool right, float dt, bool raceOn, double now) {
float dist;
c.idx = NearestIdx(c.pos, c.idx, &dist);
bool onTrack = dist < HALF_W + 1.5f;
if (raceOn) {
if (up) c.speed += ACCEL * (1.0f - fmaxf(c.speed, 0.0f) / (MAX_FWD * 1.05f)) * dt;
else if (down) c.speed -= (c.speed > 1.0f ? BRAKE : 22.0f) * dt;
}
if (!up && !down) { // coasting
float d = 9.0f * dt;
if (c.speed > d) c.speed -= d; else if (c.speed < -d) c.speed += d; else c.speed = 0;
}
c.speed -= c.speed * fabsf(c.speed) * 0.00025f * dt; // aero drag
if (!onTrack && c.speed > OFF_MAX) c.speed -= 70.0f * dt; // grass slows you down hard
c.speed = Clamp(c.speed, MAX_REV, MAX_FWD);
// steering: smoothed, less sharp at high speed, scrubs speed in corners
float target = (left ? 1.0f : 0.0f) - (right ? 1.0f : 0.0f);
if (!raceOn) target = 0.0f;
c.steer += (target - c.steer) * fminf(1.0f, 8.0f * dt);
float frac = Clamp(fabsf(c.speed) / MAX_FWD, 0.0f, 1.0f);
float rate = Lerp(2.6f, 0.9f, frac);
float grip = Clamp(c.speed / 6.0f, -1.0f, 1.0f);
c.heading += c.steer * rate * grip * dt;
if (c.speed > 0) c.speed -= fabsf(c.steer) * c.speed * 0.35f * frac * dt;
c.pos.x += sinf(c.heading) * c.speed * dt;
c.pos.z += cosf(c.heading) * c.speed * dt;
// wall at the outer edge of the run-off
c.idx = NearestIdx(c.pos, c.idx, &dist);
float lim = HALF_W + RUNOFF - 2.0f;
if (dist > lim) {
Vector3 cc = g_track[c.idx].c;
c.pos.x = cc.x + (c.pos.x - cc.x) / dist * lim;
c.pos.z = cc.z + (c.pos.z - cc.z) / dist * lim;
c.speed *= (1.0f - 5.0f * dt);
}
// lap tracking
int d = c.idx - c.lastIdx;
if (d > TRACK_N / 2) d -= TRACK_N;
if (d < -TRACK_N / 2) d += TRACK_N;
c.progress += (float)d;
c.lastIdx = c.idx;
int newLap = c.progress < 0 ? 0 : (int)(c.progress / TRACK_N);
if (newLap > c.lap) {
c.lap = newLap;
double lt = now - c.lapStart;
c.lastLap = lt;
if (c.bestLap <= 0 || lt < c.bestLap) c.bestLap = lt;
c.lapStart = now;
}
}
static void CollideCars(Car& a, Car& b) {
float dx = b.pos.x - a.pos.x, dz = b.pos.z - a.pos.z;
float dist = sqrtf(dx * dx + dz * dz);
const float minDist = 4.8f;
if (dist < minDist && dist > 0.001f) {
float push = (minDist - dist) * 0.5f;
float nx = dx / dist, nz = dz / dist;
a.pos.x -= nx * push; a.pos.z -= nz * push;
b.pos.x += nx * push; b.pos.z += nz * push;
a.speed = 0.95f; b.speed = 0.95f;
}
}
// ---------------- Drawing ----------------
static void DrawQuad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
DrawTriangle3D(a, b, c, col);
DrawTriangle3D(a, c, d, col);
}
static void DrawWheel(float cx, float cy, float cz, float r, float w, float yawDeg) {
rlPushMatrix();
rlTranslatef(cx, cy, cz);
rlRotatef(yawDeg, 0, 1, 0);
rlTranslatef(w * 0.5f, 0, 0);
rlRotatef(90, 0, 0, 1);
DrawCylinder({ 0, 0, 0 }, r, r, w, 14, Color{ 22, 22, 24, 255 });
DrawCylinder({ 0, -0.01f, 0 }, r * 0.55f, r * 0.55f, w + 0.02f, 10, Color{ 170, 170, 175, 255 });
rlPopMatrix();
}
static void DrawF1Car(const Car& c) {
Color dark = Color{ 25, 25, 28, 255 };
rlPushMatrix();
rlTranslatef(c.pos.x, 0.0f, c.pos.z);
rlRotatef(c.heading * RAD2DEG, 0, 1, 0);
DrawCube({ 0, 0.30f, 0.2f }, 1.9f, 0.18f, 3.6f, dark); // floor
DrawCube({ 0, 0.50f, -0.3f }, 1.7f, 0.42f, 2.0f, c.color); // sidepods
DrawCube({ 0, 0.68f, -0.5f }, 0.9f, 0.55f, 2.6f, c.color); // engine cover / body
DrawCube({ 0, 0.98f, -0.9f }, 0.45f, 0.40f, 0.9f, c.color); // airbox
DrawCube({ 0, 0.88f, -0.5f }, 0.28f, 0.03f, 2.6f, WHITE); // stripe
DrawCube({ 0, 0.52f, 2.1f }, 0.55f, 0.28f, 2.6f, c.color); // nose
DrawCube({ 0, 0.45f, 3.4f }, 0.30f, 0.20f, 0.5f, c.color); // nose tip
DrawCube({ 0, 0.60f, -2.1f }, 0.50f, 0.40f, 1.0f, dark); // gearbox
DrawSphere({ 0, 1.00f, 0.55f }, 0.27f, Color{ 250, 220, 30, 255 }); // helmet
DrawCube({ 0, 0.85f, 0.55f }, 0.7f, 0.1f, 0.9f, dark); // cockpit rim
// front wing + end plates
DrawCube({ 0, 0.18f, 3.55f }, 2.7f, 0.07f, 0.7f, dark);
DrawCube({ 1.38f, 0.32f, 3.55f }, 0.07f, 0.32f, 0.75f, c.color);
DrawCube({ -1.38f, 0.32f, 3.55f }, 0.07f, 0.32f, 0.75f, c.color);
// rear wing + end plates
DrawCube({ 0, 1.35f, -2.55f }, 2.1f, 0.09f, 0.7f, dark);
DrawCube({ 0, 1.05f, -2.55f }, 1.9f, 0.07f, 0.5f, dark);
DrawCube({ 0, 0.95f, -2.35f }, 0.14f, 0.7f, 0.3f, dark);
DrawCube({ 1.06f, 1.12f, -2.55f }, 0.07f, 0.75f, 0.85f, c.color);
DrawCube({ -1.06f, 1.12f, -2.55f }, 0.07f, 0.75f, 0.85f, c.color);
// wheels (front ones turn with the steering)
float yaw = c.steer * 22.0f;
DrawWheel(1.30f, 0.45f, 2.0f, 0.45f, 0.55f, yaw);
DrawWheel(-1.30f, 0.45f, 2.0f, 0.45f, 0.55f, yaw);
DrawWheel(1.25f, 0.55f, -1.8f, 0.55f, 0.85f, 0.0f);
DrawWheel(-1.25f, 0.55f, -1.8f, 0.55f, 0.85f, 0.0f);
// suspension arms
DrawCube({ 0.85f, 0.42f, 2.0f }, 0.9f, 0.05f, 0.08f, dark);
DrawCube({ -0.85f, 0.42f, 2.0f }, 0.9f, 0.05f, 0.08f, dark);
rlPopMatrix();
}
static void DrawTrack() {
DrawPlane({ 0, -0.15f, 100 }, { 3000, 3000 }, Color{ 36, 120, 52, 255 });
float WL = HALF_W + RUNOFF;
for (int i = 0; i < TRACK_N; i++) {
int j = i + 1;
// asphalt (alternating shades give a strong sense of speed)
Color asph = ((i / 3) % 2 == 0) ? Color{ 58, 58, 63, 255 } : Color{ 66, 66, 72, 255 };
DrawQuad(TP(i, -HALF_W, 0), TP(i, HALF_W, 0), TP(j, HALF_W, 0), TP(j, -HALF_W, 0), asph);
// red/white curbs
Color cc = (i % 2 == 0) ? Color{ 215, 25, 30, 255 } : WHITE;
DrawQuad(TP(i, HALF_W, 0.05f), TP(i, HALF_W + 1.8f, 0.05f), TP(j, HALF_W + 1.8f, 0.05f), TP(j, HALF_W, 0.05f), cc);
DrawQuad(TP(i, -HALF_W - 1.8f, 0.05f), TP(i, -HALF_W, 0.05f), TP(j, -HALF_W, 0.05f), TP(j, -HALF_W - 1.8f, 0.05f), cc);
// dashed centre line
if (i % 4 < 2)
DrawQuad(TP(i, -0.2f, 0.03f), TP(i, 0.2f, 0.03f), TP(j, 0.2f, 0.03f), TP(j, -0.2f, 0.03f), Color{ 225, 225, 225, 255 });
// barrier walls
Color wc = ((i / 2) % 2 == 0) ? Color{ 215, 25, 30, 255 } : WHITE;
DrawQuad(TP(i, WL, 0), TP(i, WL, 1.4f), TP(j, WL, 1.4f), TP(j, WL, 0), wc);
DrawQuad(TP(i, -WL, 0), TP(i, -WL, 1.4f), TP(j, -WL, 1.4f), TP(j, -WL, 0), wc);
}
// start / finish line + gantry + grandstand, drawn in the local frame of sample 0
const TrackPt& s = g_track[0];
Vector3 c0 = s.c, t0 = s.t, n0 = s.n;
const int COLS = 12;
float cw = 2.0f * HALF_W / COLS;
for (int row = 0; row < 2; row++) {
for (int col = 0; col < COLS; col++) {
float l0 = -HALF_W + col * cw, l1 = l0 + cw;
float d0 = row * 1.5f, d1 = d0 + 1.5f;
auto P = [&](float lat, float d) { return Vector3{ c0.x + n0.x * lat + t0.x * d, 0.06f, c0.z + n0.z * lat + t0.z * d }; };
Color ck = ((col + row) % 2 == 0) ? BLACK : WHITE;
DrawQuad(P(l0, d0), P(l1, d0), P(l1, d1), P(l0, d1), ck);
}
}
rlPushMatrix();
rlTranslatef(c0.x, 0.0f, c0.z);
rlRotatef(atan2f(t0.x, t0.z) * RAD2DEG, 0, 1, 0);
float gx = HALF_W + 3.0f;
DrawCube({ gx, 4.5f, 0 }, 1.2f, 9.0f, 1.2f, Color{ 40, 40, 45, 255 });
DrawCube({ -gx, 4.5f, 0 }, 1.2f, 9.0f, 1.2f, Color{ 40, 40, 45, 255 });
DrawCube({ 0, 9.2f, 0 }, gx * 2 + 1.2f, 1.8f, 1.4f, Color{ 215, 25, 30, 255 });
DrawCube({ 0, 9.2f, 0.75f }, gx * 2 - 4.0f, 1.0f, 0.1f, WHITE);
// grandstand on the left side of the straight
for (int k = 0; k < 4; k++) {
float hgt = 3.0f + k * 4.0f;
DrawCube({ HALF_W + RUNOFF + 6.0f + k * 3.0f, hgt * 0.5f, 8.0f }, 3.0f, hgt, 60.0f,
(k % 2 == 0) ? Color{ 90, 90, 110, 255 } : Color{ 120, 120, 140, 255 });
}
rlPopMatrix();
// trees
for (const Vector3& p : g_trees) {
DrawCube({ p.x, 1.5f, p.z }, 0.9f, 3.0f, 0.9f, Color{ 90, 55, 30, 255 });
DrawCylinder({ p.x, 2.5f, p.z }, 0.0f, 3.2f, 8.0f, 7, Color{ 20, 90, 40, 255 });
}
}
static Camera3D MakeChaseCam(const Car& c) {
Vector3 f = { sinf(c.heading), 0.0f, cosf(c.heading) };
Camera3D cam = {};
cam.position = { c.pos.x - f.x * 12.0f, 4.6f, c.pos.z - f.z * 12.0f };
cam.target = { c.pos.x + f.x * 8.0f, 1.2f, c.pos.z + f.z * 8.0f };
cam.up = { 0, 1, 0 };
cam.fovy = 62.0f + 16.0f * Clamp(fabsf(c.speed) / MAX_FWD, 0.0f, 1.0f); // speed = wider view
cam.projection = CAMERA_PERSPECTIVE;
return cam;
}
static void DrawMinimap(const Car cars[2]) {
float px = SCREEN_W / 2 - 125.0f, py = SCREEN_H - 125.0f, pw = 250.0f, ph = 115.0f;
DrawRectangle((int)px, (int)py, (int)pw, (int)ph, Fade(BLACK, 0.55f));
float ox = px + 12, oy = py + 12, w = pw - 24, h = ph - 24;
float s = fminf(w / (g_maxX - g_minX), h / (g_maxZ - g_minZ));
auto M = [&](Vector3 p) { return Vector2{ ox + (p.x - g_minX) * s, oy + (p.z - g_minZ) * s }; };
for (int i = 0; i < TRACK_N; i += 3)
DrawLineEx(M(g_track[i].c), M(g_track[(i + 3) % TRACK_N].c), 3.0f, Color{ 220, 220, 220, 255 });
for (int i = 0; i < 2; i++) DrawCircleV(M(cars[i].pos), 5.0f, cars[i].color);
}
static const char* FmtTime(double t) {
return TextFormat("%d:%05.2f", (int)(t / 60.0), fmod(t, 60.0));
}
int main() {
InitWindow(SCREEN_W, SCREEN_H, "2 Player 3D F1 Racing");
SetTargetFPS(60);
rlDisableBackfaceCulling();
rlSetClipPlanes(0.5, 2500.0); // better depth precision for the big track
BuildTrack();
const int halfW = SCREEN_W / 2;
RenderTexture2D view[2] = { LoadRenderTexture(halfW, SCREEN_H), LoadRenderTexture(halfW, SCREEN_H) };
Car cars[2];
double raceStart = GetTime() + 3.0;
ResetCars(cars, raceStart);
int winner = -1;
while (!WindowShouldClose()) {
float dt = GetFrameTime();
if (dt > 0.05f) dt = 0.05f;
double now = GetTime();
bool raceOn = (now >= raceStart) && winner < 0;
if (IsKeyPressed(KEY_R)) {
raceStart = GetTime() + 3.0;
ResetCars(cars, raceStart);
winner = -1;
}
UpdateCar(cars[0], IsKeyDown(KEY_W), IsKeyDown(KEY_S), IsKeyDown(KEY_A), IsKeyDown(KEY_D), dt, raceOn, now);
UpdateCar(cars[1], IsKeyDown(KEY_UP), IsKeyDown(KEY_DOWN), IsKeyDown(KEY_LEFT), IsKeyDown(KEY_RIGHT), dt, raceOn, now);
CollideCars(cars[0], cars[1]);
for (int i = 0; i < 2; i++) {
if (winner < 0 && cars[i].lap >= TOTAL_LAPS) {
winner = i;
cars[i].finished = true;
cars[i].finishTime = now - raceStart;
}
}
int leader = (cars[0].progress >= cars[1].progress) ? 0 : 1;
// ---- render each player's view ----
for (int i = 0; i < 2; i++) {
BeginTextureMode(view[i]);
ClearBackground(Color{ 135, 190, 235, 255 });
BeginMode3D(MakeChaseCam(cars[i]));
DrawTrack();
DrawF1Car(cars[0]);
DrawF1Car(cars[1]);
EndMode3D();
EndTextureMode();
}
BeginDrawing();
ClearBackground(BLACK);
for (int i = 0; i < 2; i++) {
DrawTextureRec(view[i].texture, { 0, 0, (float)halfW, -(float)SCREEN_H }, { (float)(i * halfW), 0 }, WHITE);
int ox = i * halfW;
Car& c = cars[i];
int lapShown = (c.lap + 1 > TOTAL_LAPS) ? TOTAL_LAPS : c.lap + 1;
double cur = (now >= raceStart && winner < 0) ? now - c.lapStart : 0.0;
DrawText(i == 0 ? "PLAYER 1 (WASD)" : "PLAYER 2 (ARROWS)", ox + 15, 12, 24, c.color);
DrawText(TextFormat("Lap %d / %d", lapShown, TOTAL_LAPS), ox + 15, 42, 28, WHITE);
DrawText(TextFormat("Time %s", FmtTime(cur)), ox + 15, 76, 20, WHITE);
if (c.lastLap > 0) DrawText(TextFormat("Last %s", FmtTime(c.lastLap)), ox + 15, 98, 20, LIGHTGRAY);
if (c.bestLap > 0) DrawText(TextFormat("Best %s", FmtTime(c.bestLap)), ox + 15, 120, 20, Color{ 190, 120, 255, 255 });
DrawText(i == leader ? "P1" : "P2", ox + halfW - 80, 10, 54, i == leader ? GOLD : LIGHTGRAY);
DrawText(TextFormat("%d", (int)(fabsf(c.speed) * 3.6f)), ox + 15, SCREEN_H - 78, 48, YELLOW);
DrawText("km/h", ox + 15 + 100, SCREEN_H - 58, 20, YELLOW);
DrawRectangle(ox + 15, SCREEN_H - 22, 200, 10, Fade(BLACK, 0.6f));
DrawRectangle(ox + 15, SCREEN_H - 22, (int)(200 * Clamp(fabsf(c.speed) / MAX_FWD, 0.0f, 1.0f)), 10, ORANGE);
}
DrawRectangle(halfW - 2, 0, 4, SCREEN_H, BLACK);
DrawMinimap(cars);
if (now < raceStart) {
int n = (int)ceil(raceStart - now);
const char* t = TextFormat("%d", n);
DrawText(t, SCREEN_W / 2 - MeasureText(t, 120) / 2, SCREEN_H / 2 - 60, 120, WHITE);
}
else if (now < raceStart + 0.8) {
DrawText("GO!", SCREEN_W / 2 - MeasureText("GO!", 120) / 2, SCREEN_H / 2 - 60, 120, GREEN);
}
if (winner >= 0) {
DrawRectangle(0, SCREEN_H / 2 - 90, SCREEN_W, 180, Fade(BLACK, 0.7f));
const char* msg = TextFormat("PLAYER %d WINS! (%s)", winner + 1, FmtTime(cars[winner].finishTime));
DrawText(msg, SCREEN_W / 2 - MeasureText(msg, 56) / 2, SCREEN_H / 2 - 45, 56, cars[winner].color);
const char* sub = "Press R to race again";
DrawText(sub, SCREEN_W / 2 - MeasureText(sub, 28) / 2, SCREEN_H / 2 + 30, 28, WHITE);
}
EndDrawing();
}
UnloadRenderTexture(view[0]);
UnloadRenderTexture(view[1]);
CloseWindow();
return 0;
}
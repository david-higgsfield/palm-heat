#pragma once

#include <cmath>

namespace PalmHeli
{
using Real = double;

constexpr Real G = 9.81;
constexpr Real StepSeconds = 1.0 / 60.0;
constexpr Real Pi = 3.14159265358979323846;
constexpr Real Deg2Rad = Pi / 180.0;
constexpr Real Rad2Deg = 180.0 / Pi;
constexpr int SkidCount = 4;
constexpr Real SkidRayUp = 0.7;

inline Real Min(Real a, Real b) { return a < b ? a : b; }
inline Real Max(Real a, Real b) { return a > b ? a : b; }
inline Real Abs(Real v) { return v < 0 ? -v : v; }
inline Real Sign(Real v) { return v >= 0 ? 1.0 : -1.0; }
inline Real Clamp(Real v, Real lo, Real hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline Real Clamp01(Real v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline Real Lerp(Real a, Real b, Real t) { return a + (b - a) * Clamp01(t); }
inline Real InverseLerp(Real a, Real b, Real v) { return a != b ? Clamp01((v - a) / (b - a)) : 0; }
inline Real Smooth01(Real t) { t = Clamp01(t); return t * t * (3 - 2 * t); }
inline Real MoveTowards(Real current, Real target, Real maxDelta)
{
    return Abs(target - current) <= maxDelta ? target : current + Sign(target - current) * maxDelta;
}
inline Real Repeat(Real t, Real length) { return Clamp(t - std::floor(t / length) * length, 0, length); }
inline Real DeltaAngle(Real current, Real target)
{
    Real d = Repeat(target - current, 360);
    if (d > 180) d -= 360;
    return d;
}

struct Vec3 { Real x = 0, y = 0, z = 0; };
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(Vec3 a, Real s) { return {a.x * s, a.y * s, a.z * s}; }
inline Real Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline Real Length(Vec3 a) { return std::sqrt(Dot(a, a)); }
inline Vec3 Normalized(Vec3 a) { const Real l = Length(a); return l > 1e-9 ? a * (1 / l) : Vec3{}; }

struct Quat { Real x = 0, y = 0, z = 0, w = 1; };
inline Quat operator*(Quat a, Quat b)
{
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z,
            a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Inverse(Quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat Normalized(Quat q)
{
    const Real l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-12 ? Quat{q.x / l, q.y / l, q.z / l, q.w / l} : Quat{};
}
inline Vec3 Rotate(Quat q, Vec3 v)
{
    const Vec3 u{q.x, q.y, q.z};
    const Vec3 t = Cross(u, v) * 2;
    return v + t * q.w + Cross(u, t);
}
inline Quat AxisAngle(Vec3 axis, Real degrees)
{
    const Real h = degrees * Deg2Rad * 0.5, s = std::sin(h);
    const Vec3 a = Normalized(axis);
    return {a.x * s, a.y * s, a.z * s, std::cos(h)};
}

inline Quat Euler(Real xDeg, Real yDeg, Real zDeg)
{
    return AxisAngle({0, 1, 0}, yDeg) * AxisAngle({1, 0, 0}, xDeg) * AxisAngle({0, 0, 1}, zDeg);
}

inline Quat Turned(Quat q, Vec3 angularVelocity, Real dt)
{
    const Real w = Length(angularVelocity);
    return w > 1e-9 ? Normalized(AxisAngle(angularVelocity, w * dt * Rad2Deg) * q) : q;
}

inline unsigned NoiseHash(int x, int y)
{
    unsigned h = static_cast<unsigned>(x) * 374761393u + static_cast<unsigned>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline Real NoiseGrad(unsigned h, Real x, Real y)
{
    switch (h & 7u)
    {
    case 0: return x + y;
    case 1: return x - y;
    case 2: return -x + y;
    case 3: return -x - y;
    case 4: return x;
    case 5: return -x;
    case 6: return y;
    default: return -y;
    }
}
inline Real Noise01(Real x, Real y)
{
    const Real fx = std::floor(x), fy = std::floor(y);
    const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
    const Real tx = x - fx, ty = y - fy;
    const Real u = tx * tx * tx * (tx * (tx * 6 - 15) + 10), v = ty * ty * ty * (ty * (ty * 6 - 15) + 10);
    const Real a = NoiseGrad(NoiseHash(ix, iy), tx, ty), b = NoiseGrad(NoiseHash(ix + 1, iy), tx - 1, ty);
    const Real c = NoiseGrad(NoiseHash(ix, iy + 1), tx, ty - 1), d = NoiseGrad(NoiseHash(ix + 1, iy + 1), tx - 1, ty - 1);
    const Real n = a + (b - a) * u + ((c + (d - c) * u) - (a + (b - a) * u)) * v;
    return Clamp01(0.5 + 0.5 * n);
}

struct Tuning
{

    Real spoolUpSeconds = 3.6;
    Real spoolDownSeconds = 9;
    Real mainRotorRevPerSec = 6.4, tailRotorRevPerSec = 27;

    Real topSpeedKmh = 220;
    Real climbRate = 12;
    Real descentRate = 10;
    Real thrustMargin = 1.85;
    Real climbGain = 2.3;
    Real landingSinkRate = 2.8;
    Real groundEffectHeight = 9;

    Real maxPitchDeg = 34;
    Real cruisePitchDeg = 22;
    Real maxPitchBackDeg = 20;
    Real maxRollDeg = 36;
    Real maxBankTurnDeg = 50;
    Real yawRateHover = 82;
    Real yawRateFast = 21;
    Real attitudeGain = 15, attitudeDamp = 7.2;
    Real yawGain = 9, yawDamp = 5.5;
    Real inputRate = 3.6;

    Real hoverBrakeDegPerMs = 3.1;
    Real hoverBrakeMaxDeg = 30;
    Real sideGrip = 1.15;
    Real weatherVane = 1.3;

    Real skidFrequency = 2.6;
    Real skidDamping = 0.8;
    Real skidFriction = 0.95;
    Real skidTravel = 0.2;

    Real autorotCarryPerMs = 0.0525;
    Real flareSeconds = 6;
    Real flareSink = 1.2;
    Real flareFloor = 2;
    Real flareSinkPerM = 0.75;

    Real health = 1000;
    Real hardLandingSpeed = 4.6;
    Real crashSpeed = 13;

    Real defaultMass = 1850;
};

struct Body
{
    Real mass = 1500;
    Real bodyLength = 10.2020626, bodyWidth = 2.54923677, bodyHeight = 3.51117778;
    Vec3 comLocal{0, 1.55, 1.45};
    Vec3 hubLocal{0, 3.3, 1.47};
    Vec3 tailHubLocal{-0.275, 2.55, -4.62};
    Vec3 skidLocal[SkidCount] = {{-1.1, 0, 3.22}, {1.1, 0, 3.22}, {-1.1, 0, 0.54}, {1.1, 0, 0.54}};
    Real rotorRadius = 5.25345659, tailRotorRadius = 0.8592713;
    int rotorBlades = 4;

    Vec3 inertia{};
    Real skidK = 0, skidC = 0, skidRest = 0;
};
inline void Setup(Body& b, const Tuning& t)
{
    const Real L = b.bodyLength, W = b.bodyWidth, H = b.bodyHeight;
    const Real wn = 2 * Pi * t.skidFrequency;
    const int n = SkidCount;
    b.skidK = b.mass * wn * wn / n;
    b.skidC = 2 * t.skidDamping * std::sqrt(b.skidK * b.mass / n);
    b.skidRest = G / (wn * wn) + 0.012;
    const Real bl = L * 0.62;
    b.inertia = Vec3{b.mass / 12 * (bl * bl + H * H), b.mass / 12 * (bl * bl + W * W), b.mass / 12 * (W * W + H * H) * 1.6} * 1.3;
}

struct World
{
    Real xMin = -469, xMax = 619, zMin = -519, zMax = 519;
    Real flightCeiling = 320;
};

struct Input
{
    Real pitch = 0;
    Real yaw = 0;
    Real lift = 0;
    Real roll = 0;
    bool pilot = false;
};
struct SkidRay
{
    bool hit = false;
    Real distance = 0;
    Vec3 normal{0, 1, 0};
};
struct Env
{
    Real heightAGL = 999;
    bool overWater = false;
    SkidRay skid[SkidCount];
    Real tiltLimitDeg = 90;
    bool noise = true;

};

struct State
{

    Vec3 com;
    Quat rot;
    Vec3 vel, angVel;

    Real rpm01 = 0;
    bool engineOn = false;
    Real engineOffTimer = 0;

    Real pitchCmd = 0, rollCmd = 0, yawCmd = 0, liftCmd = 0;

    Real pitchT = 0, rollT = 0, yawTarget = 0;
    bool yawValid = false;
    Real thrustNow = 0;

    bool skidHit[SkidCount] = {false, false, false, false};
    int skidContacts = 0;
    Real groundLoad01 = 0;
    bool hullContact = false;
    Real hullContactTime = -10;
    Real hullContactUp = 0;
    Real heightAGL = 0;
    bool overWater = false;

    bool abandoned = false;
    Real abandonedTime = 0;

    bool engineDead = false, tailDead = false, flaring = false;
    Real rotorEnergy = 1, health01 = 1, sputter = 0;
    bool hoverHold = true;
    Vec3 velBefore;
    Real landedTime = 0, airTime = 0;
    Real time = 0;
    long long steps = 0;

    int touchdowns = 0, hardLandings = 0;
    Real lastTouchSpeed = 0, hardLandingSpeed = 0;
    bool atCeiling = false;
};

inline Vec3 Up(const State& s) { return Rotate(s.rot, {0, 1, 0}); }
inline Vec3 Forward(const State& s) { return Rotate(s.rot, {0, 0, 1}); }
inline Vec3 Right(const State& s) { return Rotate(s.rot, {1, 0, 0}); }

inline Vec3 WorldPoint(const State& s, const Body& b, Vec3 local) { return s.com + Rotate(s.rot, local - b.comLocal); }
inline Vec3 RootPosition(const State& s, const Body& b) { return WorldPoint(s, b, {}); }
inline Vec3 PointVelocity(const State& s, Vec3 worldPoint) { return s.vel + Cross(s.angVel, worldPoint - s.com); }
inline Real PitchDeg(const State& s) { return std::asin(Clamp(-Forward(s).y, -1, 1)) * Rad2Deg; }
inline Real RollDeg(const State& s) { return std::asin(Clamp(-Right(s).y, -1, 1)) * Rad2Deg; }

inline Vec3 ForwardFlat(const State& s)
{
    const Vec3 fwd = Forward(s), up = Up(s);
    Vec3 f{fwd.x, 0, fwd.z};
    if (Dot(f, f) < 0.01)
    {
        const Vec3 u = fwd.y > 0 ? -up : up;
        f = {u.x, 0, u.z};
    }
    return Normalized(f);
}
inline Real HeadingDeg(const State& s) { const Vec3 f = ForwardFlat(s); return std::atan2(f.x, f.z) * Rad2Deg; }
inline Real SpeedMs(const State& s) { return Length(s.vel); }

inline Real SpeedKmh(const State& s) { const Real k = Length(s.vel) * 3.6; return Dot(s.vel, Forward(s)) < -1 ? -k : k; }
inline bool Landed(const State& s) { return s.skidContacts >= 2 || (s.hullContact && s.time - s.hullContactTime < 0.2 && SpeedMs(s) < 1.5); }
inline bool Airborne(const State& s) { return s.skidContacts == 0 && !(s.hullContact && s.time - s.hullContactTime < 0.2); }

inline bool CanExitNow(const State& s) { return Landed(s) && SpeedMs(s) < 2.2; }
inline Real Collective01(const State& s, const Tuning& t, const Body& b) { return b.mass > 0 ? Clamp01(s.thrustNow / (b.mass * G * t.thrustMargin)) : 0; }

inline bool AtRest(const State& s) { return s.landedTime > 1.5; }

inline Vec3 SkidRayOrigin(const State& s, const Body& b, int i) { return WorldPoint(s, b, b.skidLocal[i]) + Up(s) * SkidRayUp; }
inline Vec3 SkidRayDirection(const State& s) { return -Up(s); }
inline Real SkidRayLength(const Body& b) { return SkidRayUp + b.skidRest; }

inline State Parked(const Body& b, Vec3 rootOnGround, Real yawDeg)
{
    State s;
    s.rot = Euler(0, yawDeg, 0);
    s.com = rootOnGround + Vec3{0, 0.012, 0} + Rotate(s.rot, b.comLocal);
    for (int i = 0; i < SkidCount; ++i) s.skidHit[i] = true;
    s.skidContacts = SkidCount;
    s.groundLoad01 = 1;
    return s;
}

inline State Flying(const Body& b, Vec3 root, Real yawDeg, Vec3 velocity)
{
    State s;
    s.rot = Euler(0, yawDeg, 0);
    s.com = root + Rotate(s.rot, b.comLocal);
    s.vel = velocity;
    s.rpm01 = 1;
    s.engineOn = true;
    s.thrustNow = b.mass * G;
    return s;
}

inline void PilotLeft(State& s)
{
    const bool flying = !Landed(s) && s.heightAGL > 2.5;
    s.engineOffTimer = 2.2;
    if (flying) { s.abandoned = true; s.abandonedTime = 0; }
}

inline void PilotEntered(State& s) { s.abandoned = false; s.abandonedTime = 0; }

inline Real OutDistance(const World& w, Vec3 p, Vec3& inward)
{
    inward = {};
    if (p.x > w.xMax) inward.x = -(p.x - w.xMax); else if (p.x < w.xMin) inward.x = w.xMin - p.x;
    if (p.z > w.zMax) inward.z = -(p.z - w.zMax); else if (p.z < w.zMin) inward.z = w.zMin - p.z;
    const Real d = Length(inward);
    if (d > 0.001) inward = inward * (1 / d);
    return d;
}

inline Real HullContact(State& s, Vec3 normal, Real friction = 0.6)
{
    const Real into = -Dot(s.vel, normal);
    if (into > 0)
    {
        s.vel = s.vel + normal * into;
        const Real slide = Length(s.vel);
        if (slide > 1e-6) s.vel = s.vel * (Max(0, slide - friction * into) / slide);
    }
    s.hullContact = true;
    s.hullContactTime = s.time;
    s.hullContactUp = normal.y;
    return into > 0 ? into : 0;
}

inline void HullTouch(State& s)
{
    s.hullContact = true;
    s.hullContactTime = s.time;
    s.hullContactUp = 1;
}

inline void Step(State& s, const Tuning& t, const Body& b, const World& world, const Input& in, const Env& env)
{
    const Real dt = StepSeconds;
    const Real mass = b.mass;
    const bool hasPilot = in.pilot;
    s.heightAGL = env.heightAGL;
    s.overWater = env.overWater;
    s.atCeiling = false;

    {
        Real p = in.pitch, y = in.yaw, l = in.lift, r = in.roll;
        if (!hasPilot) p = y = l = r = 0;
        const Real rate = t.inputRate;
        s.pitchCmd = MoveTowards(s.pitchCmd, Clamp(p, -1, 1), rate * dt);
        s.rollCmd = MoveTowards(s.rollCmd, Clamp(r, -1, 1), rate * dt);
        s.yawCmd = MoveTowards(s.yawCmd, Clamp(y, -1, 1), rate * 1.6 * dt);
        s.liftCmd = MoveTowards(s.liftCmd, Clamp(l, -1, 1), rate * 2.2 * dt);
    }

    {
        const bool landed = Landed(s);
        if (s.engineDead) s.engineOn = false;
        else if (hasPilot) { if (!s.engineOn) { s.engineOn = true; s.engineOffTimer = 0; } }
        else if (s.engineOn && !s.abandoned) { s.engineOffTimer -= dt; if (s.engineOffTimer <= 0) s.engineOn = false; }
        else if (s.engineOn && s.abandoned && landed) { s.abandonedTime += dt; if (s.abandonedTime > 4) { s.engineOn = false; s.abandoned = false; } }

        Real target = s.engineOn ? 1 : 0;
        Real rate = 1 / Max(0.5, s.engineOn ? t.spoolUpSeconds : t.spoolDownSeconds);
        if (s.engineDead && !landed)
        {

            const Real sink = Max(0, -s.vel.y);
            target = Clamp(0.34 + sink * 0.034, 0.34, 0.7) * Lerp(0.75, 1, s.rotorEnergy);
            rate = 0.22;
        }
        s.rpm01 = MoveTowards(s.rpm01, target, rate * dt);
        if (s.engineOn && s.sputter > 0) s.rpm01 = Max(0.55, s.rpm01 - dt * 0.35);
    }

    const Vec3 up = Up(s);
    Vec3 force{}, torque{};
    Vec3 accel{};
    Vec3 alpha{};

    {
        Real total = 0, touchSpeed = 0;
        int contacts = 0;
        bool hard = false;
        const int contactsBefore = s.skidContacts;
        const Real maxLoad = mass * G * 3.5;
        for (int i = 0; i < SkidCount; ++i)
        {
            const bool was = s.skidHit[i];
            const SkidRay& h = env.skid[i];
            if (!h.hit || Dot(h.normal, up) < 0.3) { s.skidHit[i] = false; continue; }
            const Real x = SkidRayUp + b.skidRest - h.distance;
            const Vec3 n = h.normal;
            const Vec3 point = SkidRayOrigin(s, b, i) - up * h.distance;
            const Vec3 v = PointVelocity(s, point);
            const Real vn = Dot(v, n);

            const Real vTouch = !was && contactsBefore == 0 ? Max(-vn, -Dot(s.velBefore, n)) : -vn;
            if (!was) touchSpeed = Max(touchSpeed, vTouch);
            if (!was && vTouch > t.hardLandingSpeed) hard = true;
            Real f = b.skidK * x - b.skidC * vn;
            if (x > t.skidTravel) f += b.skidK * 5 * (x - t.skidTravel);
            f = Clamp(f, 0, maxLoad);

            const Vec3 vt = v - n * vn;
            const Real slide = Length(vt);
            Vec3 ff{};
            if (slide > 0.0005)
            {
                const Real want = slide * (mass / SkidCount) / dt * 0.55;
                ff = vt * (-1 / slide) * Min(want, t.skidFriction * f);
            }
            const Vec3 push = n * f + ff;
            force = force + push;
            torque = torque + Cross(point - s.com, push);
            s.skidHit[i] = true;
            ++contacts;
            total += f;
        }
        if (contactsBefore == 0 && contacts > 0) { ++s.touchdowns; s.lastTouchSpeed = touchSpeed; }
        if (hard) { ++s.hardLandings; s.hardLandingSpeed = touchSpeed; }
        s.skidContacts = contacts;
        s.groundLoad01 = Clamp01(total / (mass * G));
    }
    s.velBefore = s.vel;

    const Vec3 vel = s.vel, w = s.angVel;
    const Vec3 fwdFlat = ForwardFlat(s);
    const Vec3 rightFlat = Cross({0, 1, 0}, fwdFlat);
    const Real vF = Dot(vel, fwdFlat), vS = Dot(vel, rightFlat), speedH = std::sqrt(vF * vF + vS * vS);
    const Real yawNow = std::atan2(fwdFlat.x, fwdFlat.z) * Rad2Deg;
    if (!s.yawValid) { s.yawTarget = yawNow; s.yawValid = true; }
    const Vec3 root = RootPosition(s, b);

    const Real power = Smooth01(InverseLerp(0.7, 0.97, s.rpm01));
    const Real air = 1 - s.groundLoad01;
    const bool pilot = hasPilot && !s.abandoned;
    const Real healthPower = Lerp(0.82, 1, InverseLerp(0.15, 0.5, s.health01));
    const Real ige = env.heightAGL < t.groundEffectHeight ? 0.2 * std::pow(1 - Clamp01(env.heightAGL / t.groundEffectHeight), 2) : 0;

    {
        Real want;
        Real tMax = mass * G * t.thrustMargin * power * healthPower * (1 + ige);
        if (s.engineDead)
        {

            const Real sink = Max(0, -vel.y);
            Real carry = Clamp(0.2 + sink * t.autorotCarryPerMs, 0.2, 1.02) * Lerp(0.55, 1, s.rotorEnergy);
            s.flaring = false;
            if (s.liftCmd > 0.1 && s.rotorEnergy > 0)
            {
                const Real allowed = t.flareSink + Max(0, env.heightAGL - t.flareFloor) * t.flareSinkPerM;
                const Real brake = s.liftCmd * Clamp((sink - allowed) * 0.9, 0, 2.0);
                if (brake > 0.001)
                {
                    carry += brake;
                    s.rotorEnergy = Max(0, s.rotorEnergy - dt / Max(0.5, t.flareSeconds));
                    s.flaring = true;
                }
            }
            want = mass * G * carry;
            tMax = want;
        }
        else if (!pilot)
        {

            want = s.abandoned ? mass * G * Lerp(0.97, 0.72, Clamp01(s.abandonedTime / 2.5)) : 0;
            if (s.abandoned) s.abandonedTime += dt;
        }
        else
        {
            Real vzT = s.liftCmd > 0.02 ? s.liftCmd * t.climbRate : s.liftCmd < -0.02 ? s.liftCmd * t.descentRate : 0;
            const Real sinkLimit = Lerp(t.landingSinkRate, t.descentRate, InverseLerp(1.2, 15, env.heightAGL));
            vzT = Max(vzT, -sinkLimit);
            const Real room = world.flightCeiling - root.y;
            vzT = Min(vzT, Max(-4, room * 0.4));
            if (room < 5 && s.liftCmd > 0.3) s.atCeiling = true;
            const Real az = Clamp((vzT - vel.y) * t.climbGain, -0.55 * G, 0.62 * G);
            want = mass * (G + az) / Max(up.y, 0.42);

            if (s.skidContacts >= 2 && s.liftCmd <= 0.02 && speedH < 3 && vel.y < 0.6) want = mass * G * (s.liftCmd < -0.02 ? 0.06 : 0.22);
        }
        want = Clamp(want, 0, tMax);
        s.thrustNow = MoveTowards(s.thrustNow, want, mass * G * (want > s.thrustNow ? (s.engineDead ? 12 : 2.6) : 3.4) * dt);
        if (s.thrustNow > tMax) s.thrustNow = tMax;
        force = force + up * s.thrustNow;
    }

    Real pT = 0, rT = 0, yawRate = 0;
    Real authority = power * Smooth01(InverseLerp(0.3, 0.85, air));
    if (s.engineDead) authority = 0.55 * InverseLerp(0.2, 0.5, s.rpm01) * Smooth01(InverseLerp(0.3, 0.85, air));
    if (pilot || (s.engineDead && hasPilot))
    {

        Real outK = 0;
        {
            Vec3 inward;
            const Real d = OutDistance(world, root, inward);
            if (d > 0) { const Real outSpeed = -Dot(vel, inward); outK = outSpeed > -2 ? Clamp01(d / 110) : 0; }
        }
        const Real noseDown = Lerp(t.maxPitchDeg, t.cruisePitchDeg, Clamp01(vF / (t.topSpeedKmh / 3.6)));
        if (Abs(s.pitchCmd) > 0.03 || !s.hoverHold) pT = s.pitchCmd > 0 ? s.pitchCmd * noseDown * (1 - outK) : s.pitchCmd * t.maxPitchBackDeg;
        else pT = -Clamp(vF * t.hoverBrakeDegPerMs, -t.hoverBrakeMaxDeg * 0.75, t.hoverBrakeMaxDeg);
        yawRate = s.yawCmd * Lerp(t.yawRateHover, t.yawRateFast, InverseLerp(4, t.topSpeedKmh / 3.6 * 0.9, speedH));

        Real coord = std::atan(Max(0, vF) * yawRate * Deg2Rad / G) * Rad2Deg * Smooth01(InverseLerp(5, 16, vF));
        coord = Clamp(coord, -t.maxBankTurnDeg, t.maxBankTurnDeg);
        if (Abs(s.rollCmd) > 0.03 || !s.hoverHold) rT = Clamp(s.rollCmd * t.maxRollDeg + coord, -56, 56);
        else rT = coord - Clamp(vS * t.hoverBrakeDegPerMs, -t.hoverBrakeMaxDeg, t.hoverBrakeMaxDeg) * (1 - Smooth01(InverseLerp(9, 22, speedH)));
    }
    else if (s.abandoned)
    {

        pT = s.pitchT + ((env.noise ? Noise01(s.time * 0.31, 3.3) : 0.5) - 0.42) * 26 * dt;
        rT = s.rollT + ((env.noise ? Noise01(7.1, s.time * 0.27) : 0.5) - 0.5) * 34 * dt;
        authority *= 0.5;
    }
    pT = Clamp(pT, -env.tiltLimitDeg, env.tiltLimitDeg);
    rT = Clamp(rT, -env.tiltLimitDeg, env.tiltLimitDeg);
    s.pitchT = MoveTowards(s.pitchT, pT, 95 * dt);
    s.rollT = MoveTowards(s.rollT, rT, 120 * dt);

    Real headingRate = 0;
    if (air > 0.5 && authority > 0.05)
    {
        headingRate = yawRate;
        if (speedH > 6 && vF > 2)
        {
            const Real slip = std::atan2(vS, Max(vF, 2)) * Rad2Deg;
            headingRate += Clamp(slip, -35, 35) * t.weatherVane * Smooth01(InverseLerp(6, 24, speedH));
        }

        {
            Vec3 inward;
            const Real d = OutDistance(world, root, inward);
            if (d > 0)
            {
                const Real wantYaw = std::atan2(inward.x, inward.z) * Rad2Deg;
                const Real diff = DeltaAngle(yawNow, wantYaw);
                headingRate += Clamp(diff, -1, 1) * 34 * Clamp01(d / 70) * (Abs(diff) > 12 ? 1 : Abs(diff) / 12);
            }
        }
        s.yawTarget += headingRate * dt;
        const Real lead = DeltaAngle(yawNow, s.yawTarget);
        if (Abs(lead) > 28) s.yawTarget = yawNow + Sign(lead) * 28;
    }
    else s.yawTarget = yawNow;

    if (authority > 0.001)
    {
        const Quat qt = Euler(s.pitchT, s.yawTarget, -s.rollT);
        Quat qe = qt * Inverse(s.rot);
        if (qe.w < 0) qe = {-qe.x, -qe.y, -qe.z, -qe.w};
        const Real sn = std::sqrt(Max(0, 1 - qe.w * qe.w));
        const Real ang = 2 * std::acos(Clamp(qe.w, -1, 1));
        const Vec3 e = sn > 1e-6 ? Vec3{qe.x / sn, qe.y / sn, qe.z / sn} * ang : Vec3{};
        const Real eY = e.y, wY = w.y;
        const Vec3 eT{e.x, 0, e.z}, wT{w.x, 0, w.z};
        Vec3 a = eT * t.attitudeGain - wT * t.attitudeDamp;
        const Real am = Length(a);
        if (am > 7.5) a = a * (7.5 / am);
        Real ya = Clamp(eY * t.yawGain - (wY - headingRate * Deg2Rad) * t.yawDamp, -4.5, 4.5);
        if (s.tailDead) ya = 0;
        alpha = alpha + (a + Vec3{0, ya, 0}) * authority;

        if (air > 0.9 && env.noise) alpha = alpha + Vec3{Noise01(s.time * 0.9, 1.7) - 0.5, 0, Noise01(4.2, s.time * 0.8) - 0.5} * 0.22;
    }
    if (s.tailDead && power > 0.1 && air > 0.3) alpha.y += 1.0 * power;

    if (s.hullContact && s.time - s.hullContactTime < 0.1 && s.hullContactUp > 0.5 && s.skidContacts < 2)
    {
        const Vec3 axis = Cross(up, {0, 1, 0});
        const Real sn = Length(axis);
        const Real angle = std::atan2(sn, up.y);
        const Vec3 e = sn > 1e-6 ? axis * (angle / sn) : Vec3{};
        alpha = alpha + e * 8.0 - Vec3{w.x, 0, w.z} * 5.0;
    }

    {
        const Real vTop = t.topSpeedKmh / 3.6;
        const Real cF = G * std::tan(t.cruisePitchDeg * Deg2Rad) / (vTop * vTop);
        const Real grip = t.sideGrip * Smooth01(InverseLerp(5, 20, speedH)) * Clamp01(air * 2);
        accel = accel - fwdFlat * (cF * vF * Abs(vF) * (vF < 0 ? 3.2 : 1.0))
                      - rightFlat * (vS * grip + cF * 3.2 * vS * Abs(vS))
                      - Vec3{0, 1, 0} * (0.018 * vel.y * Abs(vel.y));
    }

    {
        Vec3 inward;
        const Real d = OutDistance(world, root, inward);
        if (d > 0)
        {
            const Real outSpeed = -Dot(vel, inward);
            accel = accel + inward * (Clamp(d * 0.07, 0, 7) + Max(0, outSpeed) * Clamp01(d / 90) * 0.9);
        }
    }

    {
        accel = accel + force * (1 / mass) + Vec3{0, -G, 0};

        const Vec3 tl = Rotate(Inverse(s.rot), torque);
        alpha = alpha + Rotate(s.rot, Vec3{tl.x / b.inertia.x, tl.y / b.inertia.y, tl.z / b.inertia.z});
        s.vel = s.vel + accel * dt;
        s.angVel = (s.angVel + alpha * dt) * (1 / (1 + 0.25 * dt));
        const Real wl = Length(s.angVel);
        if (wl > 7) s.angVel = s.angVel * (7 / wl);
        s.com = s.com + s.vel * dt;
        s.rot = Turned(s.rot, s.angVel, dt);
    }

    {
        const bool still = !hasPilot && s.rpm01 <= 0 && s.skidContacts >= 3 && Dot(s.vel, s.vel) < 0.004 && Dot(s.angVel, s.angVel) < 0.002;
        s.landedTime = still ? s.landedTime + dt : 0;
        s.airTime = Airborne(s) ? s.airTime + dt : 0;
    }
    s.time += dt;
    ++s.steps;
}

inline Env FlatGround(const State& s, const Body& b, Real groundY, Real tiltLimitDeg = 90)
{
    Env e;
    e.heightAGL = RootPosition(s, b).y - groundY;
    e.tiltLimitDeg = tiltLimitDeg;
    const Vec3 dir = SkidRayDirection(s);
    const Real length = SkidRayLength(b);
    for (int i = 0; i < SkidCount; ++i)
    {
        const Vec3 o = SkidRayOrigin(s, b, i);
        if (dir.y < -1e-6)
        {
            const Real d = (o.y - groundY) / -dir.y;
            if (d >= 0 && d <= length) { e.skid[i].hit = true; e.skid[i].distance = d; e.skid[i].normal = {0, 1, 0}; }
        }
    }
    return e;
}

inline const char* StateWord(const State& s)
{
    return s.engineDead ? "AUTOROT" : s.abandoned ? "ABANDONED" : Landed(s) ? (s.rpm01 > 0.05 ? "GROUND" : "PARKED") : "FLY";
}
}

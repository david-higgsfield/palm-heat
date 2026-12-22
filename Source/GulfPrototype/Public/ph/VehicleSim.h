#pragma once

#include "ph/VehicleSpecs.h"

#include <array>
#include <limits>

namespace ph::vehicle
{

	inline constexpr float kFixedDt = 1.f / 60.f;
	inline constexpr float kPadDt = 0.02f;

	inline constexpr int FL = 0, FR = 1, RL = 2, RR = 3;
	inline constexpr int kFanRays = 5;
	inline constexpr float kBumpStopZone = 0.04f, kWheelInertia = 1.4f, kGravity = 9.81f;
	inline constexpr float kDriveEfficiency = 0.9f;
	inline constexpr std::array<float, kFanRays> kFanSin = { 0.f, 0.3746f, -0.3746f, 0.7071f, -0.7071f };
	inline constexpr std::array<float, kFanRays> kFanCos = { 1.f, 0.9272f, 0.9272f, 0.7071f, 0.7071f };
	inline constexpr int kMaxGears = 8;

	struct GroundBody
	{
		bool present = false;
		bool kinematic = false;
		Vec3 linearVelocity{}, angularVelocity{}, worldCenterOfMass{};
		EntityId id = kNoEntity;
		constexpr Vec3 PointVelocity(Vec3 worldPoint) const { return linearVelocity + Cross(angularVelocity, worldPoint - worldCenterOfMass); }
	};

	struct Wheel
	{
		Vec3 restLocal{};
		bool front = false, left = false, driven = false;
		float radius = 0.34f;
		float k = 0, cBump = 0, cRebound = 0, preload = 0, staticLoad = 0, kArb = 0;

		bool grounded = false;
		Vec3 point{}, normal{};
		SurfaceType surface = SurfaceType::Asphalt;
		GroundBody ground{};
		bool hasCollider = false;
		float x = 0, xPrev = 0;
		float fz = 0;

		float omega = 0;
		bool sliding = false;
		float fyLag = 0;
		float driveTorque = 0, brakeTorque = 0;
		float slipAngle = 0, slipSpeed = 0;
		float slipLong = 0;
		float skid = 0;
		float steerDeg = 0, spinDeg = 0;
		bool popped = false;
		float camberDeg = 0, toeDeg = 0;
		float fx = 0, fy = 0;
	};

	struct Car
	{
		Tuning tuning{};
		bool isPolice = false;
		float mass = 1500.f, wheelbase = 2.7f, track = 1.55f, comZ = 0.f;
		Vec3 centerOfMass{};
		Vec3 inertiaTensor{ 1.f, 1.f, 1.f };
		float linearDamping = 0.f, angularDamping = 0.05f, maxAngularVelocity = 12.f;
		std::array<float, kMaxGears> gearRatio{};
		int gearCount = 0;
		float reverseRatio = 0, peakTorque = 0, dragK = 0, omegaRedline = 0;
		float maxHealth = 1000.f;
		float length = 4.6f, width = 1.85f, height = 1.4f;
	};

	struct State
	{
		std::array<Wheel, 4> wheels{};

		float inThrottle = 0, inSteer = 0; bool inHandbrake = false, inHorn = false;
		float lastInputTime = -100.f;
		bool hasDriver = false, driverIsPlayer = false;

		bool aiControlled = false;

		bool cheapContacts = false;

		bool crewOut = false;

		float throttle = 0, brake = 0, steer = 0;
		bool handbrake = false;
		int gear = 0;
		float rpm = 0, rpmSmooth = 0, shiftT = 0, shiftCooldown = 0, reverseTimer = 0, forwardTimer = 0, tcCut = 0;
		float engineOffTimer = 0; bool engineOn = false;
		int groundedCount = 0; float airTime = 0;
		float steerDegNow = 0;
		Vec3 lastVelocity{}, accelLocal{};
		float upsideDownTimer = 0;
		float sleepTimer = 0; bool dormant = false;
		Vec3 lastAngularVelocity{};
		float tipGuardUntil = 0;
		bool lastDriverWasPlayer = false, coasting = false; float lastDriverTime = -100.f;
		float bodySlip = 0;

		float steerLockDeg = 30.f;
	};

	struct Pose
	{
		Vec3 position{}; Quat rotation{};
		Vec3 linearVelocity{}, angularVelocity{};
		constexpr Vec3 Up() const { return rotation * kUp; }
		constexpr Vec3 Forward() const { return rotation * kForward; }
		constexpr Vec3 Right() const { return rotation * kRight; }
		constexpr Vec3 TransformPoint(Vec3 local) const { return position + rotation * local; }
		constexpr Vec3 InverseTransformDirection(Vec3 world) const { return Inverse(rotation) * world; }
	};
	constexpr Vec3 WorldCenterOfMass(const Car& c, const Pose& p) { return p.TransformPoint(c.centerOfMass); }
	constexpr Vec3 PointVelocity(const Car& c, const Pose& p, Vec3 worldPoint) { return p.linearVelocity + Cross(p.angularVelocity, worldPoint - WorldCenterOfMass(c, p)); }

	struct Situation
	{
		bool destroyed = false, drowned = false;
		bool burning = false;
		bool engineSputter = false;
		bool hijackTarget = false;
		bool bodySleeping = false;
		constexpr bool Drivable() const { return !destroyed && !drowned; }
	};

	struct WheelRays { Vec3 origin{}; std::array<Vec3, kFanRays> dir{}; float maxDistance = 0; };
	struct RayPlan { std::array<WheelRays, 4> wheel{}; int rayCount = kFanRays; };

	struct RayHit
	{
		bool hit = false;
		float distance = 0;
		Vec3 point{}, normal{};
		SurfaceType surface = SurfaceType::Concrete;
		GroundBody body{};
	};
	using RayHits = std::array<std::array<RayHit, kFanRays>, 4>;

	struct StepOutput
	{
		std::array<Vec3, 4> wheelForce{};
		std::array<Vec3, 4> wheelForcePoint{};
		std::array<bool, 4> wheelForceOn{};
		std::array<bool, 4> reactionOnGround{};
		Vec3 force{};
		Vec3 torque{};
		bool downforceOn = false; Vec3 downforce{}, downforcePoint{};
		bool setAngularVelocity = false; Vec3 angularVelocity{};
		bool putToSleep = false;
	};

	constexpr float SpeedKmh(const Pose& p) { return Dot(p.linearVelocity, p.Forward()) * 3.6f; }
	inline float SpeedMs(const Pose& p) { return Length(p.linearVelocity); }
	constexpr float EngineRpm01(const Car& c, const State& s) { return Clamp01(s.rpmSmooth / c.tuning.redline); }
	constexpr bool HasAIDriver(const State& s, const Situation& sit) { return s.aiControlled && !sit.destroyed && !s.crewOut; }
	constexpr bool HornOn(const State& s, const Situation& sit) { return s.inHorn && sit.Drivable() && (s.hasDriver || s.aiControlled); }
	constexpr float GearRatioNow(const Car& c, const State& s) { return s.gear > 0 ? c.gearRatio[static_cast<std::size_t>(s.gear - 1)] : (s.gear < 0 ? -c.reverseRatio : 0.f); }
	constexpr float MaxSkid(const State& s)
	{
		float m = 0.f;
		for (const Wheel& w : s.wheels) { if (w.grounded && w.skid > m) { m = w.skid; } }
		return m;
	}

	constexpr VehicleCameraHints CameraHints(const BodySpec& v)
	{
		VehicleCameraHints h{};
		h.length = v.length; h.width = v.width; h.height = v.height;
		h.firstPersonLocal = { -v.width * 0.2f, v.height * 0.86f, v.length * 0.05f };
		h.chaseDistance = Max(4.6f, v.length * 1.12f + 0.4f);
		h.chaseHeight = Max(1.45f, v.height * 1.08f);
		return h;
	}

	constexpr float TorqueShapeRaw(float r, float smooth) { return r < 0.58f ? Lerp(0.6f, 1.f, smooth) : Lerp(1.f, 0.8f, (r - 0.58f) / 0.42f); }

	constexpr float TorqueShape(float r)
	{
		r = Clamp(r, 0.05f, 1.2f);
		float s = TorqueShapeRaw(r, SmoothStep(0.f, 1.f, r / 0.58f));
		if (r > 1.f) { s *= Clamp01(1.f - (r - 1.f) * 14.f); }
		return s;
	}

	inline void Setup(Car& car, State& st, const BodySpec& visual, const Tuning& tuning)
	{
		car = Car{}; st = State{};
		car.tuning = tuning;
		const Tuning& t = car.tuning;
		car.isPolice = visual.vehicleClass == VehicleClass::Police;
		car.length = visual.length; car.width = visual.width; car.height = visual.height;
		car.mass = (visual.massKg > 500.f && visual.massKg < 30000.f && Abs(visual.massKg - 1500.f) > 0.5f) ? visual.massKg : t.defaultMass;
		const float R = Clamp(visual.wheelRadius, 0.2f, 0.6f);
		const float halfTrackF = visual.trackFront * 0.5f, halfTrackR = visual.trackRear * 0.5f, halfWb = visual.wheelbase * 0.5f;
		for (int i = 0; i < 4; i++)
		{
			Wheel& w = st.wheels[static_cast<std::size_t>(i)];
			w.front = i < 2; w.left = (i & 1) == 0; w.radius = R;
			if (visual.hasWheelPositions) { w.restLocal = visual.wheelLocal[i]; }
			else { w.restLocal = { (w.left ? -1.f : 1.f) * (w.front ? halfTrackF : halfTrackR), R, w.front ? halfWb : -halfWb }; }
			w.driven = t.layout == DriveLayout::AWD || ((t.layout == DriveLayout::FWD) == w.front);
			w.x = 0.f; w.xPrev = 0.f;
		}
		const float zF = (st.wheels[FL].restLocal.z + st.wheels[FR].restLocal.z) * 0.5f, zR = (st.wheels[RL].restLocal.z + st.wheels[RR].restLocal.z) * 0.5f;
		car.wheelbase = Max(1.2f, zF - zR);
		car.track = Max(1.f, Abs(st.wheels[FR].restLocal.x - st.wheels[FL].restLocal.x));
		car.comZ = zR + car.wheelbase * t.frontWeight;
		Vec3 com = visual.hasCenterOfMass ? visual.centerOfMassLocal : Vec3{ 0.f, t.comHeight, car.comZ };
		com.x = 0.f;
		car.centerOfMass = com;
		const float mass = car.mass;
		const float L = visual.length, W = visual.width, H = Max(1.f, visual.height) * 0.75f;
		car.inertiaTensor = { mass / 12.f * (L * L + H * H), mass / 12.f * (L * L + W * W), mass / 12.f * (W * W + H * H) * 1.25f };
		car.linearDamping = 0.f; car.angularDamping = 0.05f; car.maxAngularVelocity = 12.f;

		const float frontLoad = mass * kGravity * Clamp01((com.z - zR) / car.wheelbase) * 0.5f;
		const float rearLoad = mass * kGravity * 0.5f - frontLoad;
		for (Wheel& w : st.wheels)
		{
			const float load = w.front ? frontLoad : rearLoad; const float m = load / kGravity;
			const float f = w.front ? t.rideFreqFront : t.rideFreqRear; const float wn = 2.f * kPi * f;
			w.k = m * wn * wn; w.preload = kGravity / (wn * wn); w.staticLoad = load;
			const float cc = 2.f * Sqrt(w.k * m);
			w.cBump = cc * t.dampBump; w.cRebound = cc * t.dampRebound;
			w.kArb = w.k * (w.front ? t.antiRollFront : t.antiRollRear);
			w.fz = load;
		}

		car.omegaRedline = t.redline * kPi / 30.f;
		car.peakTorque = t.powerKW * 1000.f / (0.8f * car.omegaRedline);
		const float vTop = t.topSpeedKmh / 3.6f, v1 = t.firstGearTopKmh / 3.6f;
		const float gTop = 0.95f * car.omegaRedline / (vTop / R), g1 = car.omegaRedline / (v1 / R);
		const int n = ClampI(t.gearCount, 3, 8);
		car.gearCount = n;
		for (int i = 0; i < n; i++) { car.gearRatio[static_cast<std::size_t>(i)] = g1 * Pow(gTop / g1, static_cast<float>(i) / static_cast<float>(n - 1)); }
		car.reverseRatio = g1 * 0.95f;
		const float pTop = car.peakTorque * TorqueShape(0.95f) * 0.95f * car.omegaRedline * kDriveEfficiency;
		car.dragK = Max(0.2f, (pTop / vTop - t.rollResist * mass * kGravity) / (vTop * vTop));
		car.maxHealth = t.health;
	}

	constexpr void Wake(State& st) { if (st.dormant) { st.dormant = false; st.sleepTimer = 0.f; } }

	constexpr void PutToSleep(State& st) { st.dormant = true; st.throttle = 0.f; st.brake = 0.f; st.gear = 0; st.engineOn = false; }

	constexpr void SetInput(State& st, float throttleIn, float steerIn, bool handbrakeIn, bool hornIn, float time)
	{
		st.inThrottle = Clamp(throttleIn, -1.f, 1.f); st.inSteer = Clamp(steerIn, -1.f, 1.f);
		st.inHandbrake = handbrakeIn; st.inHorn = hornIn; st.lastInputTime = time;
		if (st.dormant && (Abs(st.inThrottle) > 0.01f || Abs(st.inSteer) > 0.01f)) { Wake(st); }
	}

	struct DriverChange { bool engineStarted = false; };

	constexpr DriverChange SetDriver(State& st, bool present, bool isPlayer, float time, float speedSqr, const Situation& sit)
	{
		DriverChange r{};
		const bool wasPlayer = st.driverIsPlayer && st.hasDriver;
		const bool hadDriver = st.hasDriver;
		st.hasDriver = present; st.driverIsPlayer = present && isPlayer;
		if (present)
		{
			Wake(st);
			if (isPlayer) { st.aiControlled = false; st.cheapContacts = false; }
			if (sit.Drivable() && !st.engineOn) { st.engineOn = true; r.engineStarted = true; }
			if (st.gear == 0) { st.gear = 1; }
			st.engineOffTimer = 0.f;
			st.lastInputTime = time;
			st.coasting = false;
		}
		else
		{
			st.inThrottle = 0.f; st.inHorn = false; st.inHandbrake = false;
			st.engineOffTimer = 12.f;

			if (hadDriver) { st.lastDriverWasPlayer = wasPlayer; st.lastDriverTime = time; }
			st.coasting = hadDriver && speedSqr > 2.5f * 2.5f;
		}
		return r;
	}

	namespace detail
	{

		inline void DriverLogic(const Car& car, State& st, const Situation& sit, float dt, float time, float vLong, float speed)
		{
			float thr = st.inThrottle, steerIn = st.inSteer; bool hb = st.inHandbrake;
			const bool hasDriver = st.hasDriver || st.aiControlled;
			const bool drivable = sit.Drivable();
			if (st.aiControlled && !st.hasDriver && sit.hijackTarget) { thr = vLong > 0.6f ? -1.f : 0.f; hb = vLong < 2.f; st.lastInputTime = time; }
			if (st.coasting && (hasDriver || speed < 1.2f || time - st.lastDriverTime > 25.f)) { st.coasting = false; }
			if (!hasDriver || !drivable || time - st.lastInputTime > 0.5f) { thr = 0.f; steerIn = 0.f; hb = (!hasDriver || !drivable) && !st.coasting; }
			if (!st.engineOn && hasDriver && drivable) { st.engineOn = true; }
			if (!hasDriver && st.engineOn) { st.engineOffTimer -= dt; if (st.engineOffTimer <= 0.f) { st.engineOn = false; } }
			if (!drivable) { st.engineOn = false; }

			float tThr = 0.f, tBrk = 0.f;

			if (!hasDriver) { st.gear = 0; tBrk = st.coasting ? 0.16f : 0.f; }
			else if (st.gear >= 0)
			{
				if (st.gear == 0) { st.gear = 1; }
				if (thr >= 0.f) { tThr = thr; st.reverseTimer = 0.f; }
				else if (vLong > 1.0f) { tBrk = -thr; st.reverseTimer = 0.f; }
				else
				{
					st.reverseTimer += dt; tBrk = vLong > 0.25f ? -thr : 0.f;
					if (st.reverseTimer > 0.16f) { st.gear = -1; st.reverseTimer = 0.f; st.forwardTimer = 0.f; st.shiftCooldown = 0.3f; }
				}
			}
			else
			{
				if (thr <= 0.f) { tThr = -thr; st.forwardTimer = 0.f; }
				else if (vLong < -1.0f) { tBrk = thr; st.forwardTimer = 0.f; }
				else
				{
					st.forwardTimer += dt; tBrk = vLong < -0.25f ? thr : 0.f;
					if (st.forwardTimer > 0.1f) { st.gear = 1; st.forwardTimer = 0.f; st.shiftCooldown = 0.3f; }
				}
			}
			if (!st.engineOn) { tThr = 0.f; }
			if (sit.engineSputter) { tThr *= 0.35f; }
			st.throttle = MoveTowards(st.throttle, tThr, (tThr > st.throttle ? 7.f : 12.f) * dt);
			st.brake = MoveTowards(st.brake, tBrk, (tBrk > st.brake ? 9.f : 14.f) * dt);
			st.handbrake = hb;

			const float rateIn = car.tuning.steerRateIn * Lerp(1.f, 0.5f, InverseLerp(6.f, 45.f, speed));
			const bool analog = Abs(steerIn) > 0.02f && Abs(steerIn) < 0.98f;
			const bool returning = Abs(steerIn) < Abs(st.steer) - 0.001f || (steerIn != 0.f && st.steer != 0.f && Sign(steerIn) != Sign(st.steer));
			const float rate = (st.aiControlled || analog) ? 9.f : (returning ? car.tuning.steerRateOut : rateIn);
			st.steer = MoveTowards(st.steer, steerIn, rate * dt);
		}

		inline void Steering(const Car& car, State& st, const Pose& pose, float vLong, float speed, Vec3 right)
		{
			const Tuning& t = car.tuning;
			const float vf = Max(Abs(vLong), 1.f);
			const float latCap = t.gripFront * kGravity;
			const float lockKin = Atan(car.wheelbase * latCap / (vf * vf)) * kRad2Deg;
			const float lockMax = Min(t.maxSteerDeg, lockKin + t.peakSlipDeg * t.highSpeedSteer);
			st.steerLockDeg = lockMax;
			float delta = st.steer * lockMax;

			const Vec3 rearPos = pose.TransformPoint({ 0.f, st.wheels[RL].restLocal.y, (st.wheels[RL].restLocal.z + st.wheels[RR].restLocal.z) * 0.5f });
			const Vec3 vRear = PointVelocity(car, pose, rearPos);
			const float vLatRear = Dot(vRear, right);
			st.bodySlip = speed > 2.f ? Atan2(vLatRear, Max(Abs(vLong), 3.f)) * kRad2Deg : 0.f;
			if (vLong > 4.f && st.groundedCount >= 2)
			{
				const float cs = st.aiControlled ? 0.55f : t.counterSteer;
				const float excess = Sign(st.bodySlip) * Max(0.f, Abs(st.bodySlip) - 2.5f);
				delta += Clamp(excess * cs, -24.f, 24.f);
			}
			delta = Clamp(delta, -t.maxSteerDeg, t.maxSteerDeg);
			st.steerDegNow = delta;

			const float a = Abs(delta) * kDeg2Rad;
			float inner = delta, outer = delta;
			if (a > 0.002f)
			{
				const float rad = car.wheelbase / Tan(a);
				inner = Atan(car.wheelbase / Max(0.5f, rad - car.track * 0.5f)) * kRad2Deg * Sign(delta);
				outer = Atan(car.wheelbase / (rad + car.track * 0.5f)) * kRad2Deg * Sign(delta);
			}
			st.wheels[FL].steerDeg = delta < 0.f ? inner : outer;
			st.wheels[FR].steerDeg = delta < 0.f ? outer : inner;
			st.wheels[RL].steerDeg = 0.f; st.wheels[RR].steerDeg = 0.f;
		}

		inline float WheelRadiusNow(const Wheel& w) { return w.popped ? w.radius * 0.8f : w.radius; }

		inline void PlanRays(const Car& car, const State& st, const Pose& pose, int i, Vec3 up, Vec3 fwd, WheelRays& out)
		{
			const Wheel& w = st.wheels[static_cast<std::size_t>(i)];
			const float top = car.tuning.bump + kBumpStopZone, maxS = top + car.tuning.droop;
			const float R = WheelRadiusNow(w);
			out.origin = pose.TransformPoint(w.restLocal + Vec3{ 0.f, top, 0.f });
			const Vec3 wf = w.front ? AngleAxis(w.steerDeg, up) * fwd : fwd;
			for (int k = 0; k < kFanRays; k++) { out.dir[static_cast<std::size_t>(k)] = -up * kFanCos[static_cast<std::size_t>(k)] + wf * kFanSin[static_cast<std::size_t>(k)]; }
			out.maxDistance = maxS + R;
		}

		inline void Contacts(const Car& car, State& st, const Pose& pose, const RayHits& hits, float dt, Vec3 up)
		{
			const Tuning& t = car.tuning;
			const float top = t.bump + kBumpStopZone, maxS = top + t.droop;
			st.groundedCount = 0;
			const int rays = st.cheapContacts ? 1 : kFanRays;
			for (int i = 0; i < 4; i++)
			{
				Wheel& w = st.wheels[static_cast<std::size_t>(i)];
				const float R = WheelRadiusNow(w);
				const Vec3 hub = pose.TransformPoint(w.restLocal + Vec3{ 0.f, top, 0.f });
				float bestS = std::numeric_limits<float>::max(); const RayHit* best = nullptr;
				const float sPrev = top - w.x;
				for (int k = 0; k < rays; k++)
				{
					const RayHit& h = hits[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)];
					if (!h.hit) { continue; }
					const float ds = h.distance * kFanSin[static_cast<std::size_t>(k)];
					if (Abs(ds) > R) { continue; }
					const float s = h.distance * kFanCos[static_cast<std::size_t>(k)] - Sqrt(R * R - ds * ds);
					if (k != 0 && Dot(h.normal, up) < 0.35f)
					{

						const float hAboveBottom = Dot(h.point - (hub - up * (sPrev + R)), up);
						if (hAboveBottom > R * 0.6f) { continue; }
					}
					if (s < bestS) { bestS = s; best = &h; }
				}
				w.xPrev = w.x;
				if (best != nullptr && bestS <= maxS + 0.004f)
				{
					const float xm = top - bestS;
					w.x = Min(xm, w.x + 4.5f * dt);
					w.x = Max(w.x, -t.droop);
					w.grounded = true; st.groundedCount++;
					const float nd = Dot(best->normal, up);
					w.normal = nd > 0.6f ? best->normal : (nd > 0.2f ? Normalized(best->normal + up) : up);
					const Vec3 centre = hub - up * (top - w.x);
					w.point = centre - w.normal * R;
					w.hasCollider = true; w.surface = best->surface; w.ground = best->body;
				}
				else
				{
					w.grounded = false; w.x = MoveTowards(w.x, -t.droop, 3.f * dt);
					w.normal = up; w.point = hub - up * (top - w.x + R); w.fz = 0.f;
				}
			}
			st.airTime = st.groundedCount == 0 ? st.airTime + dt : 0.f;
		}

		inline void Suspension(const Car& car, State& st, const Pose& pose)
		{
			const Tuning& t = car.tuning;
			for (Wheel& w : st.wheels)
			{
				if (!w.grounded) { w.fz = 0.f; continue; }
				const Vec3 centre = w.point + w.normal * w.radius;
				float v = -Dot(PointVelocity(car, pose, centre), w.normal);
				v = Clamp(v, -5.f, 5.f);
				float spring = w.k * (w.x + w.preload);
				if (w.x > t.bump) { spring += w.k * 6.f * (w.x - t.bump); }
				const float knee = 0.3f;
				const float av = Abs(v);
				const float dv = av < knee ? av : knee + (av - knee) * 0.42f;
				const float damp = (v > 0.f ? w.cBump : -w.cRebound) * dv;
				w.fz = spring + damp;
			}

			for (int a = 0; a < 2; a++)
			{
				Wheel& l = st.wheels[static_cast<std::size_t>(a * 2)]; Wheel& r = st.wheels[static_cast<std::size_t>(a * 2 + 1)];
				if (!l.grounded && !r.grounded) { continue; }
				const float arb = Clamp(l.kArb * (l.x - r.x), -l.staticLoad * 0.7f, l.staticLoad * 0.7f);
				if (l.grounded) { l.fz += arb; }
				if (r.grounded) { r.fz -= arb; }
			}
			for (Wheel& w : st.wheels)
			{
				if (!w.grounded) { continue; }
				w.fz = Clamp(w.fz, 0.f, w.staticLoad * 7.f);
			}
		}

		inline void Drivetrain(const Car& car, State& st, float dt, float vLong)
		{
			const Tuning& t = car.tuning;
			const float R = st.wheels[RL].radius;
			int nDriven = 0; float omegaDriven = 0.f;
			for (const Wheel& w : st.wheels) { if (w.driven) { nDriven++; omegaDriven += w.omega; } }
			omegaDriven /= static_cast<float>(MaxI(1, nDriven));

			float G = st.gear > 0 ? car.gearRatio[static_cast<std::size_t>(st.gear - 1)] : (st.gear < 0 ? -car.reverseRatio : 0.f);
			float rpmWheels = Abs(omegaDriven * G) * 30.f / kPi;
			const float rpmRoad = Abs(vLong / R * G) * 30.f / kPi;

			st.shiftT = Max(0.f, st.shiftT - dt); st.shiftCooldown = Max(0.f, st.shiftCooldown - dt);
			if (st.gear > 0 && st.shiftT <= 0.f && st.shiftCooldown <= 0.f && st.groundedCount >= 2)
			{
				const float upRpm = t.redline * Lerp(0.5f, 0.93f, st.throttle);
				if (rpmRoad > upRpm && st.gear < car.gearCount) { st.gear++; st.shiftT = t.shiftTime; st.shiftCooldown = 0.45f; }
				else if (st.gear > 1)
				{
					const float lower = rpmRoad * car.gearRatio[static_cast<std::size_t>(st.gear - 2)] / car.gearRatio[static_cast<std::size_t>(st.gear - 1)];
					const float down = t.redline * Lerp(0.3f, 0.5f, st.throttle);
					const bool kick = st.throttle > 0.85f && lower < t.redline * 0.8f;
					if ((rpmRoad < down && lower < t.redline * 0.88f) || kick) { st.gear--; st.shiftCooldown = 0.5f; st.shiftT = t.shiftTime * 0.5f; }
				}
				G = car.gearRatio[static_cast<std::size_t>(st.gear - 1)];
				rpmWheels = Abs(omegaDriven * G) * 30.f / kPi;
			}

			const float launch = t.idle + st.throttle * (t.redline * 0.46f - t.idle);
			st.rpm = st.engineOn ? Max(rpmWheels, st.gear == 0 ? t.idle + st.throttle * (t.redline * 0.7f - t.idle) : launch) : 0.f;
			st.rpm = Min(st.rpm, t.redline * 1.03f);
			st.rpmSmooth = Lerp(st.rpmSmooth, st.rpm, 1.f - Exp(-dt * 14.f));

			const float tc = st.aiControlled ? 1.f : t.tractionControl;
			float slipNow = 0.f;
			for (const Wheel& w : st.wheels) { if (w.driven && w.grounded && w.sliding) { slipNow = Max(slipNow, Abs(w.slipLong)); } }
			float cutWant = 0.f;
			if (tc > 0.f && st.throttle > 0.05f)
			{
				const float allowed = Lerp(8.5f, 0.5f, tc);
				cutWant = Clamp01((slipNow - allowed) / Max(0.8f, allowed * 0.45f));
			}
			st.tcCut = MoveTowards(st.tcCut, cutWant, (cutWant > st.tcCut ? 22.f : 5.f) * dt);

			float engineT = 0.f;
			if (st.engineOn && st.gear != 0)
			{
				const float limiter = rpmWheels > t.redline ? 0.f : 1.f;
				const float cut = st.shiftT > 0.f ? 0.f : 1.f;
				engineT = st.throttle * car.peakTorque * TorqueShape(st.rpm / t.redline) * limiter * cut * (1.f - 0.93f * st.tcCut);

				if (st.throttle < 0.05f && rpmWheels > t.idle * 1.15f)
				{
					engineT -= t.engineBrake * car.mass * R / (Abs(car.gearRatio[0]) * kDriveEfficiency) * (rpmWheels / t.redline) * (1.f - st.throttle * 20.f);
				}
			}
			const float wheelT = engineT * G * kDriveEfficiency;

			const float maxBrake = t.brakeG * car.mass * kGravity;
			for (Wheel& w : st.wheels)
			{
				const float share = !w.driven ? 0.f : (t.layout == DriveLayout::AWD ? (w.front ? t.awdFrontShare : 1.f - t.awdFrontShare) * 0.5f : 0.5f);
				float dT = wheelT * share;
				const float mu = (w.front ? t.gripFront : t.gripRear) * t.longGrip;
				const float cap = mu * Max(w.fz, 0.f) * w.radius;
				if (st.aiControlled && Abs(dT) > cap * 0.95f) { dT = Sign(dT) * cap * 0.95f; }
				if (engineT < 0.f && Abs(dT) > cap * 0.45f) { dT = Sign(dT) * cap * 0.45f; }
				w.driveTorque = dT;
				float bF = st.brake * maxBrake * (w.front ? t.brakeBiasFront : 1.f - t.brakeBiasFront) * 0.5f;
				if (st.handbrake && !w.front) { bF = Max(bF, 2.5f * w.staticLoad * t.longGrip); }
				w.brakeTorque = bF * w.radius;
			}
		}

		inline void Tyres(const Car& car, State& st, const Pose& pose, float dt, Vec3 up, Vec3 fwd, StepOutput& out)
		{
			const Tuning& t = car.tuning;
			const float C = 1.4f;
			const float peak = t.peakSlipDeg * kDeg2Rad;
			const float B = 2.0835f / peak;
			const float G = st.gear > 0 ? car.gearRatio[static_cast<std::size_t>(st.gear - 1)] : (st.gear < 0 ? car.reverseRatio : 0.f);
			const float nDriven = t.layout == DriveLayout::AWD ? 4.f : 2.f;
			for (int i = 0; i < 4; i++)
			{
				Wheel& w = st.wheels[static_cast<std::size_t>(i)];
				const float R = w.radius;
				if (!w.grounded || w.fz <= 1.f)
				{

					const float inertiaA = kWheelInertia + (w.driven ? t.engineInertia * G * G / nDriven : 0.f);
					w.omega += w.driveTorque / inertiaA * dt;
					const float bd = w.brakeTorque / inertiaA * dt;
					w.omega = Abs(w.omega) <= bd ? 0.f : w.omega - Sign(w.omega) * bd;
					w.omega = Clamp(w.omega, -car.omegaRedline / Max(1.f, Abs(G)) * 1.05f, car.omegaRedline / Max(1.f, Abs(G)) * 1.05f + 400.f * (w.driven ? 0.f : 1.f));
					w.skid = 0.f; w.fyLag = 0.f; w.sliding = false; w.fx = 0.f; w.fy = 0.f; w.slipSpeed = 0.f;
					continue;
				}
				const Vec3 n = w.normal;
				const Vec3 wf = AngleAxis(w.steerDeg + w.toeDeg, up) * fwd;
				const Vec3 f = Normalized(ProjectOnPlane(wf, n));
				const Vec3 s = Cross(n, f);
				Vec3 v = PointVelocity(car, pose, w.point);
				if (w.hasCollider && w.ground.present) { v -= w.ground.PointVelocity(w.point); }
				const float vLong = Dot(v, f), vLat = Dot(v, s);
				const float vTot = Sqrt(vLong * vLong + vLat * vLat);

				const TyreSurfaceInfo surf = TyreSurface(w.surface);
				float mu = (w.front ? t.gripFront : t.gripRear) * surf.grip;
				mu *= Clamp(1.f - t.loadSensitivity * (w.fz / w.staticLoad - 1.f), 0.7f, 1.12f);
				if (w.popped) { mu *= 0.55f; }
				const float fMax = mu * w.fz;
				const float fMaxX = fMax * t.longGrip;
				const float mEff = w.fz / kGravity;

				const float alpha = Atan2(vLat, Max(Abs(vLong), 1.5f));
				float fyTarget = -fMax * Sin(C * Atan(B * alpha));
				if (vTot < 3.f)
				{
					const float stick = Clamp(-vLat * mEff / dt * 0.55f, -fMax, fMax);
					fyTarget = Lerp(stick, fyTarget, InverseLerp(1.f, 3.f, vTot));
				}
				w.fyLag += (fyTarget - w.fyLag) * Clamp(Max(vTot, 6.f) * dt / 0.3f, 0.3f, 1.f);
				w.slipAngle = alpha;

				const float fDrive = w.driveTorque / R;
				const float rollF = (t.rollResist + surf.drag + (w.popped ? 0.06f : 0.f)) * w.fz;
				float brakeF = w.brakeTorque / R;
				const bool locks = st.handbrake && !w.front;
				if (!locks)
				{

					const float room = 0.97f * fMaxX - (fDrive * vLong < 0.f ? Abs(fDrive) : 0.f);
					brakeF = Min(brakeF, Max(0.f, room));
				}
				const float resist = brakeF + rollF;
				const float fStop = Clamp(-vLong * mEff / dt * 0.6f, -resist, resist);
				const float fxDemand = fDrive + fStop;

				float fx = 0.f, fy = 0.f;
				if (!w.sliding && Abs(fxDemand) > fMaxX * 1.02f && (Abs(fDrive) > fMaxX * 0.5f || vTot > 1.5f))
				{
					w.sliding = true; w.omega = vLong / R;
				}
				if (w.sliding)
				{
					const float ux = w.omega * R - vLong, uy = -vLat;
					const float u = Sqrt(ux * ux + uy * uy);
					const float un = Sqrt(ux * ux + uy * uy + 0.12f);
					const float kSlide = Lerp(1.f, t.slideGrip, SmoothStep(0.f, 1.f, InverseLerp(1.f, 9.f, u)));
					fx = fMaxX * kSlide * ux / un; fy = fMax * kSlide * uy / un;
					const float inertia = kWheelInertia + (w.driven ? t.engineInertia * G * G / nDriven : 0.f);
					float om = w.omega + (w.driveTorque - fx * R) / inertia * dt;
					const float bd = (w.brakeTorque + rollF * R) / inertia * dt;
					om = Abs(om) <= bd ? 0.f : om - Sign(om) * bd;
					w.omega = om;
					w.slipSpeed = u; w.slipLong = ux;
					w.fyLag = fy;
					if (Abs(w.omega * R - vLong) < 0.7f && Abs(fxDemand) < fMaxX * 0.9f) { w.sliding = false; w.slipLong = 0.f; }
				}
				else
				{
					fx = Clamp(fxDemand, -fMaxX, fMaxX);
					const float left = Sqrt(Max(0.02f, 1.f - (fx / fMaxX) * (fx / fMaxX)));
					fy = Clamp(w.fyLag, -fMax * left, fMax * left);
					w.omega = vLong / R; w.slipLong = 0.f;
					const float aPeak = Abs(alpha) / peak;
					w.slipSpeed = vTot > 2.f ? Max(0.f, aPeak - 1.f) * Abs(vLat) : 0.f;
				}
				w.fx = fx; w.fy = fy;
				const float sk = InverseLerp(1.2f, 7.f, w.slipSpeed);
				w.skid = MoveTowards(w.skid, sk, (sk > w.skid ? 9.f : 4.f) * dt);

				const Vec3 force = n * w.fz + f * fx + s * fy;
				out.wheelForceOn[static_cast<std::size_t>(i)] = true;
				out.wheelForce[static_cast<std::size_t>(i)] = force;
				out.wheelForcePoint[static_cast<std::size_t>(i)] = w.point + up * 0.07f;
				out.reactionOnGround[static_cast<std::size_t>(i)] = w.hasCollider && w.ground.present && !w.ground.kinematic;
			}
		}

		inline void Aero(const Car& car, const State& st, const Pose& pose, Vec3 vel, float speed, Vec3 up, Vec3 fwd, float vLong, StepOutput& out)
		{
			if (speed < 0.5f) { return; }
			out.force += -vel * (car.dragK * speed);
			if (st.groundedCount >= 2)
			{
				out.downforceOn = true;
				out.downforce = -up * (car.tuning.downforce * vLong * vLong);
				out.downforcePoint = WorldCenterOfMass(car, pose) - fwd * 0.2f;
			}
		}

		inline void Assists(const Car& car, State& st, const Pose& pose, float dt, Vec3 up, float vLong, float speed, StepOutput& out)
		{

			const float esc = st.aiControlled ? 1.f : car.tuning.stability;
			if (esc > 0.f && st.groundedCount >= 3 && speed > 7.f && !st.handbrake && vLong > 0.f)
			{
				const float yaw = Dot(pose.angularVelocity, up);
				float want = vLong * Tan(st.steerDegNow * kDeg2Rad) / car.wheelbase;
				const float lim = car.tuning.gripRear * kGravity / Max(speed, 1.f) * 1.15f;
				want = Clamp(want, -lim, lim);
				const float err = yaw - want;
				const float dead = st.aiControlled ? 0.05f : 0.22f;
				if (Abs(err) > dead)
				{
					const float corr = -(err - Sign(err) * dead) * car.inertiaTensor.y * 3.2f * esc;
					out.torque += up * corr;
				}
			}

			if (st.groundedCount == 0 && st.airTime > 0.15f)
			{
				out.torque += -pose.angularVelocity * (car.inertiaTensor.x * 0.6f);
			}

			const float upDot = Dot(up, kUp);
			if (upDot < 0.35f && speed < 2.5f && Length(pose.angularVelocity) < 1.5f)
			{
				st.upsideDownTimer += dt;
				if (st.upsideDownTimer > 1.4f && (st.hasDriver || st.aiControlled))
				{
					Vec3 axis = Cross(up, kUp);
					if (SqrMagnitude(axis) < 0.01f) { axis = pose.Forward(); }
					out.torque += Normalized(axis) * (car.mass * 7.5f);
					out.force += kUp * (car.mass * 4.2f);
				}
			}
			else { st.upsideDownTimer = 0.f; }
		}

		inline void TipGuard(const Car& car, const Pose& pose, const Situation& sit, float dt, Vec3 up, Vec3 fwd, Vec3 right, StepOutput& out)
		{
			if (sit.destroyed || up.y < 0.45f) { return; }
			const Vec3 w = pose.angularVelocity;
			const float k = 1.f - Exp(-dt * 8.f);
			out.setAngularVelocity = true;
			out.angularVelocity = w - fwd * (Dot(w, fwd) * k) - right * (Dot(w, right) * k * 0.9f);
			const Vec3 lean = Cross(up, kUp);
			const float sn = Length(lean);
			if (sn > 0.14f) { out.torque += lean / sn * ((sn - 0.14f) * car.mass * 45.f); }
		}
	}

	inline bool StepBegin(const Car& car, State& st, const Pose& pose, const Situation& sit, float dt, float time, RayPlan& plan)
	{
		if (st.dormant)
		{
			if (sit.bodySleeping) { return false; }
			st.dormant = false;
		}
		const Vec3 up = pose.Up(), fwd = pose.Forward(), right = pose.Right();
		const Vec3 vel = pose.linearVelocity;
		const float vLongBody = Dot(vel, fwd), speed = Length(vel);
		st.accelLocal = pose.InverseTransformDirection((vel - st.lastVelocity) / dt); st.lastVelocity = vel;

		detail::DriverLogic(car, st, sit, dt, time, vLongBody, speed);
		detail::Steering(car, st, pose, vLongBody, speed, right);
		plan.rayCount = st.cheapContacts ? 1 : kFanRays;
		for (int i = 0; i < 4; i++) { detail::PlanRays(car, st, pose, i, up, fwd, plan.wheel[static_cast<std::size_t>(i)]); }
		return true;
	}

	inline void StepEnd(const Car& car, State& st, const Pose& pose, const Situation& sit, const RayHits& hits, float dt, float time, StepOutput& out)
	{
		out = StepOutput{};
		const Vec3 up = pose.Up(), fwd = pose.Forward(), right = pose.Right();
		const Vec3 vel = pose.linearVelocity;
		const float vLongBody = Dot(vel, fwd), speed = Length(vel);

		detail::Contacts(car, st, pose, hits, dt, up);
		detail::Suspension(car, st, pose);
		detail::Drivetrain(car, st, dt, vLongBody);
		detail::Tyres(car, st, pose, dt, up, fwd, out);
		detail::Aero(car, st, pose, vel, speed, up, fwd, vLongBody, out);
		detail::Assists(car, st, pose, dt, up, vLongBody, speed, out);
		if (time < st.tipGuardUntil) { detail::TipGuard(car, pose, sit, dt, up, fwd, right, out); }

		const Vec3 angNow = out.setAngularVelocity ? out.angularVelocity : pose.angularVelocity;
		const bool idle = !st.hasDriver && !st.aiControlled && speed < 0.06f && SqrMagnitude(angNow) < 0.0025f && st.groundedCount >= 3 && !sit.burning;
		st.sleepTimer = idle ? st.sleepTimer + dt : 0.f;
		if (st.sleepTimer > 1.2f) { PutToSleep(st); out.putToSleep = true; }
		st.lastAngularVelocity = angNow;
	}

	constexpr void Teleported(State& st)
	{
		st.lastVelocity = {};
		for (Wheel& w : st.wheels) { w.x = 0.f; w.xPrev = 0.f; w.omega = 0.f; w.sliding = false; w.fyLag = 0.f; }
		st.dormant = false; st.sleepTimer = 0.f;
	}

	constexpr void SetSpeed(const Car& car, State& st, Vec3 forward, float ms)
	{
		st.lastVelocity = forward * ms;
		for (Wheel& w : st.wheels) { w.omega = ms / w.radius; }
		if (st.gear < 1) { st.gear = 1; }
		while (st.gear < car.gearCount && Abs(ms / st.wheels[RL].radius * car.gearRatio[static_cast<std::size_t>(st.gear - 1)]) > car.omegaRedline * 0.7f) { st.gear++; }
		st.engineOn = true;
	}

	constexpr void QARoll(const Car& car, State& st, Vec3 forward, float ms, float time)
	{
		SetSpeed(car, st, forward, ms); st.coasting = true; st.lastDriverTime = time; st.dormant = false; st.sleepTimer = 0.f;
	}

	constexpr void ResetState(State& st)
	{
		for (Wheel& w : st.wheels) { w.popped = false; w.skid = 0.f; w.camberDeg = 0.f; w.toeDeg = 0.f; }
		st.throttle = 0.f; st.brake = 0.f; st.steer = 0.f; st.inThrottle = 0.f; st.inSteer = 0.f; st.inHandbrake = false; st.inHorn = false; st.gear = 0; st.engineOn = false;
		st.hasDriver = false; st.driverIsPlayer = false; st.crewOut = false; st.coasting = false;
	}

	inline constexpr float kSameLevel = 0.55f;
	inline constexpr float kBelow = 38.f;
	struct LevelledContact { bool ignore = false; bool changed = false; Vec3 normal{}; };
	inline LevelledContact LevelContact(Vec3 normal, float floorYA, float floorYB, float relativeSpeedSqr)
	{
		LevelledContact r{}; r.normal = normal;
		if (Abs(floorYA - floorYB) > kSameLevel) { return r; }
		if (relativeSpeedSqr > kBelow * kBelow) { return r; }
		const float h2 = normal.x * normal.x + normal.z * normal.z;
		if (h2 > 0.9995f) { return r; }
		if (h2 < 0.01f) { r.ignore = true; return r; }
		const float inv = 1.f / Sqrt(h2);
		r.changed = true; r.normal = { normal.x * inv, 0.f, normal.z * inv };
		return r;
	}
}

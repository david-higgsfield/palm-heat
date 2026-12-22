#pragma once

#include "ph/TrafficGraph.h"

namespace ph::traffic
{
	enum class DriverMode : std::uint8_t { Cruise, Panic, Frozen };

	enum class Why : std::uint8_t { None, Junction, JunctionRed, JunctionCrossing, Car, GivingWay, VehicleNotMine, Body, Person, PersonNear, EasingOver, PushingPast, PlayerAtDoor };

	struct WP
	{
		Vec3 p{}; float vmax = 0.f; int lane = 0;
		bool stopLine = false;
		int junction = 0;
		bool clearJunction = false;
		bool exitEnd = false;
		bool straightAhead = false;
		bool turn = false;
	};
	inline constexpr int kRouteCapacity = 192;

	struct SelfCar
	{
		EntityId id = kNoEntity; int instanceId = 0;
		Vec3 position{}; Quat rotation{};
		float speedMs = 0.f;
		float speedKmh = 0.f;
		float length = 4.6f, width = 1.9f, wheelbase = 2.7f, steerLockDeg = 34.f;
		bool destroyed = false, hasDriver = false, aiControlled = true;
		constexpr Vec3 Forward() const { return rotation * kForward; }
		constexpr Vec3 Right() const { return rotation * kRight; }
		constexpr Vec3 ToLocal(Vec3 world) const { return Inverse(rotation) * (world - position); }
		constexpr Vec3 ToWorld(Vec3 local) const { return rotation * local + position; }
	};

	struct OtherCar
	{
		EntityId id = kNoEntity;
		bool active = false;
		Vec3 position{}, forward = kForward, velocity{};
		float length = 4.6f, width = 1.9f;
		float speedMs = 0.f;
		bool destroyed = false, hasDriver = false, aiControlled = false, isPolice = false, crewOut = false, driverIsPlayer = false;
	};

	constexpr bool Abandoned(const OtherCar& o) { return o.destroyed || (!o.hasDriver && !o.aiControlled) || (o.isPolice && o.crewOut); }

	struct OtherDriver { EntityId leadCar = kNoEntity; float routeOffset = 0.f; int instanceId = 0; };

	struct ForeignBody { EntityId id = kNoEntity; Vec3 position{}, centerOfMass{}, velocity{}; float upY = 1.f, mass = 0.f; };

	struct VehicleHit { EntityId body = kNoEntity; bool trafficCar = false; Vec3 closestToStart{}; };

	struct Box { Vec3 center{}, extents{}; };

	struct PersonHit
	{
		EntityId collider = kNoEntity;
		EntityId lyingKey = kNoEntity;
		bool hasBody = false;
		bool bodyIsMine = false;
		bool bodyOnVehicleLayer = false;
		bool kinematic = false;
		bool ragdollLayer = false;
		Box bounds{};
	};
	struct PlayerInfo { bool exists = false, dead = false, inVehicle = false, drivesTrafficCar = false; Vec3 position{}; };

	struct LyingTable
	{
		struct Entry { EntityId key = kNoEntity; float first = 0.f, last = 0.f; };
		std::array<Entry, 49> entries{}; int count = 0;
		constexpr float For(EntityId key, bool note, float now)
		{
			if (key == kNoEntity) { return 0.f; }
			int found = -1;
			for (int i = 0; i < count; i++) { if (entries[static_cast<std::size_t>(i)].key == key) { found = i; break; } }
			if (found >= 0 && now - entries[static_cast<std::size_t>(found)].last < 30.f)
			{
				Entry& e = entries[static_cast<std::size_t>(found)];
				e.last = now;
				return now - e.first;
			}
			if (!note) { return 0.f; }
			if (count > 48) { count = 0; found = -1; }
			if (found >= 0) { entries[static_cast<std::size_t>(found)] = { key, now, now }; } else { entries[static_cast<std::size_t>(count++)] = { key, now, now }; }
			return 0.f;
		}
	};

	inline constexpr int kSamples = 18;
	struct Samples { std::array<Vec3, kSamples> p{}; std::array<float, kSamples> d{}; int n = 0; };

	struct Input { float throttle = 0.f, steer = 0.f; bool handbrake = false, horn = false; };

	struct DriverState
	{
		DriverMode mode = DriverMode::Cruise;
		bool recycleRequested = false; float bornTime = 0.f;
		bool heavy = false;
		bool enabled = true;
		std::array<WP, kRouteCapacity> route{}; int routeCount = 0;
		int wi = 0, tailLane = -1; bool tailIsExit = false;
		float pace = 1.f, headway = 1.f;
		float speedCap = 999.f;
		int holding = -1; float holdSince = 0.f, releaseAt = 0.f;
		float thinkClock = 0.f, leadDist = 999.f, leadSpeed = 0.f, pedDist = 999.f, leadReach = 0.f;
		float pedNearDist = 999.f;
		bool bodyAhead = false;
		float pedLateral = 0.f, pedSide = 0.f, pedWait = 0.f; EntityId pedCol = kNoEntity, pedLyingKey = kNoEntity;
		EntityId leadCar = kNoEntity;
		EntityId leadForeign = kNoEntity; bool leadCrossing = false;
		float foreignLo = 0.f, foreignHi = 0.f, bodyLo = 0.f, bodyHi = 0.f;
		float obstacleWait = 0.f, nextSidestep = 0.f, passOverUntil = 0.f, shoveUntil = 0.f, gaveWayUntil = 0.f;
		float blockedTime = 0.f, bypass = 0.f, bypassTarget = 0.f, bypassLeft = 0.f, hornUntil = 0.f, nextHorn = 0.f;
		float stuckTime = 0.f, reverseUntil = 0.f, reverseSteer = 0.f; int stuckCount = 0;
		float panicUntil = 0.f, frozenUntil = 0.f;
		float lastSteer = 0.f, cmdThrottle = 0.f, nextRelocalize = 0.f;
		float standOff = 0.f; EntityId standOffWith = kNoEntity;
		float stillTime = 0.f;
		float travelled = 0.f; Vec3 lastPos{};
		int prevLane = -1, curLane = -1;
		Why why = Why::None;
		int gaveWay = 0, steppedRound = 0, easedOver = 0, pushedPast = 0;
	};

	inline constexpr float kBodyStepAfter = 2.5f, kBodyEaseAfter = 8.f, kDownStepAfter = 3.f, kDownPushAfter = 9.f;
	inline constexpr float kTurnHurry = 1.25f;
	inline constexpr float kReverseMs = 2.2f;

	inline constexpr int kBehindMask = (1 << Layers::Default) | (1 << Layers::Building) | (1 << Layers::Props) | (1 << Layers::Vehicle) | (1 << Layers::NoCamCollide) | (1 << Layers::Character) | (1 << Layers::PlayerBody) | (1 << Layers::Ragdoll);
	inline constexpr int kWalkerMask = (1 << Layers::Character) | (1 << Layers::PlayerBody);
	inline constexpr int kPedMask = (1 << Layers::Character) | (1 << Layers::Ragdoll);

	template <class W>
	struct Driver
	{
		DriverState& s; const SelfCar& car; W& w; float now;

		void Start() { s.pace = w.Range(0.85f, 1.12f); s.headway = w.Range(0.8f, 1.3f); s.bornTime = now; }

		void ResetForReuse()
		{
			s.mode = DriverMode::Cruise; s.recycleRequested = false; s.bornTime = now; s.stillTime = 0.f; s.heavy = false;
			s.pace = w.Range(0.85f, 1.12f); s.headway = w.Range(0.8f, 1.3f);
			s.holding = -1; s.thinkClock = 0.f; s.leadDist = 999.f; s.leadSpeed = 0.f; s.pedDist = 999.f; s.pedNearDist = 999.f; s.bodyAhead = false; s.pedWait = 0.f; s.pedCol = kNoEntity; s.pedLyingKey = kNoEntity;
			s.leadReach = 0.f; s.leadCar = kNoEntity;
			s.blockedTime = 0.f; s.bypass = 0.f; s.bypassTarget = 0.f; s.bypassLeft = 0.f; s.hornUntil = 0.f; s.nextHorn = 0.f;
			s.stuckTime = 0.f; s.reverseUntil = 0.f; s.reverseSteer = 0.f; s.stuckCount = 0; s.panicUntil = 0.f; s.frozenUntil = 0.f;
			s.lastSteer = 0.f; s.cmdThrottle = 0.f; s.nextRelocalize = 0.f; s.standOff = 0.f; s.standOffWith = kNoEntity; s.travelled = 0.f;
			s.leadForeign = kNoEntity; s.leadCrossing = false; s.obstacleWait = 0.f; s.nextSidestep = 0.f; s.passOverUntil = 0.f; s.shoveUntil = 0.f; s.gaveWayUntil = 0.f;
			s.routeCount = 0; s.wi = 0; s.tailLane = -1; s.tailIsExit = false; s.why = Why::None;
		}

		void OnGunshot(Vec3 p, float radius) { const float r = Min(radius, 45.f); if (SqrMagnitude(p - car.position) > r * r) { return; } React(w.Value()); }
		void OnExplosion(Vec3 p) { if (SqrMagnitude(p - car.position) > 60.f * 60.f) { return; } React(0.5f); }

		void React(float roll)
		{
			if (s.mode == DriverMode::Panic) { s.panicUntil = now + w.Range(8.f, 13.f); return; }
			if (roll < 0.22f) { s.mode = DriverMode::Frozen; s.frozenUntil = now + w.Range(2.5f, 5.f); s.panicUntil = s.frozenUntil + w.Range(7.f, 11.f); }
			else { s.mode = DriverMode::Panic; s.panicUntil = now + w.Range(8.f, 13.f); ReleaseJunction(); }
		}

		void QAForget()
		{
			ReleaseJunction();
			s.mode = DriverMode::Cruise; s.pedWait = 0.f; s.blockedTime = 0.f; s.obstacleWait = 0.f; s.bypass = 0.f; s.bypassTarget = 0.f; s.bypassLeft = 0.f;
			s.passOverUntil = 0.f; s.shoveUntil = 0.f; s.reverseUntil = 0.f; s.stuckTime = 0.f; s.standOff = 0.f; s.thinkClock = 0.f;
		}
		void QAFreeze(float seconds) { s.mode = DriverMode::Frozen; s.frozenUntil = now + seconds; s.panicUntil = 0.f; ReleaseJunction(); }

		void Disable() { if (!s.enabled) { return; } s.enabled = false; ReleaseJunction(); }

		void OnDriverChanged(bool hasDriver) { if (hasDriver) { Disable(); } }

		WP& R(int i) { return s.route[static_cast<std::size_t>(i)]; }
		float RouteSpeedLimit() { return s.wi < s.routeCount ? R(MinI(s.wi + 1, s.routeCount - 1)).vmax : 10.f; }
		bool Waiting() const { return s.holding < 0 && s.cmdThrottle <= 0.f && car.speedMs < 0.5f; }

		constexpr bool Long() const { return car.length > 6.5f; }

		float RouteOffset()
		{
			if (s.routeCount < 2) { return 0.f; }
			Vec3 dir{}; Vec3 o = car.position - PointAhead(car.position, 0.f, dir); o.y = 0.f;
			return Length(o);
		}

		void Add(const WP& p) { if (s.routeCount < kRouteCapacity) { R(s.routeCount++) = p; } }
		void StartOnLane(int laneId, float along)
		{
			ReleaseJunction();
			s.routeCount = 0; s.wi = 0; s.bypass = 0.f; s.bypassTarget = 0.f; s.blockedTime = 0.f;
			const GraphLane& l = Lane(laneId);
			along = Clamp(along, 0.f, l.len - 1.f);
			WP first; first.p = l.a + l.dir * along; first.vmax = l.speed * s.pace; first.lane = l.id;
			Add(first);
			AppendLaneEnd(l);
			s.tailLane = l.id; s.tailIsExit = l.exit;
			Extend();
			s.lastPos = car.position;
		}

		bool Relocalize()
		{
			float along = 0.f;
			const int lane = Nearest(car.position, car.Forward(), along, 80.f);
			if (lane < 0) { return false; }
			StartOnLane(lane, along + 4.f);
			return true;
		}
		void AppendLaneEnd(const GraphLane& l)
		{
			WP e; e.p = l.b; e.vmax = l.speed * s.pace; e.lane = l.id; e.stopLine = !l.exit && !IsBend(l.junctionB); e.junction = l.junctionB; e.exitEnd = l.exit; e.straightAhead = true;
			Add(e);
		}

		int ChooseNext(const GraphLane& l)
		{
			if (l.nextCount == 0) { return -1; }
			int pick = l.next[static_cast<std::size_t>(w.RangeInt(0, l.nextCount))];
			if (s.heavy)
			{
				int ok = 0;
				for (int i = 0; i < l.nextCount; i++) { if (HeavyOk(Lane(l.next[static_cast<std::size_t>(i)]))) { ok++; } }
				if (ok > 0)
				{
					int want = w.RangeInt(0, ok);
					for (int i = 0; i < l.nextCount; i++) { if (HeavyOk(Lane(l.next[static_cast<std::size_t>(i)])) && want-- == 0) { pick = l.next[static_cast<std::size_t>(i)]; break; } }
				}
			}
			return pick;
		}

		void Extend()
		{
			int guard = 0;
			while (!s.tailIsExit && RemainingLength() < 90.f && guard++ < 6 && s.routeCount + kTurnSteps + 1 <= kRouteCapacity)
			{
				const GraphLane& l = Lane(s.tailLane);
				const int nx = ChooseNext(l);
				if (nx < 0) { s.tailIsExit = true; WP& e = R(s.routeCount - 1); e.exitEnd = true; e.stopLine = false; break; }
				const Turn t = GetTurn(l.id, nx);
				const GraphLane& nl = Lane(nx);
				R(s.routeCount - 1).straightAhead = t.straight;
				const float vturn = t.straight ? Min(l.speed, nl.speed) * s.pace : Clamp(Sqrt(2.7f * t.radius), 3.2f, 9.f) * (s.heavy ? 0.72f : 1.f);

				float wide = 0.f; Vec3 outDir{};
				if (!t.straight)
				{
					const float turnSide = Cross(l.dir, nl.dir).y;
					if (turnSide > 0.5f) { wide = Clamp(0.5f + (car.length - 4.6f) * 0.36f, 0.5f, 3.0f); }
					else if (turnSide < -0.5f && car.length > 6.5f) { wide = Clamp((car.length - 6.f) * 0.3f, 0.2f, 1.7f); }
					if (wide > 0.f) { outDir = Normalized(l.dir - nl.dir); }
				}
				for (int i = 1; i < kTurnSteps; i++)
				{
					WP p; p.p = t.pts[static_cast<std::size_t>(i)] + outDir * (wide * Sin(kPi * static_cast<float>(i) / static_cast<float>(kTurnSteps))); p.vmax = vturn; p.lane = nx; p.turn = !t.straight;
					Add(p);
				}
				WP in; in.p = nl.a; in.vmax = t.straight ? nl.speed * s.pace : vturn * 1.3f; in.lane = nx; in.clearJunction = true; in.junction = l.junctionB; in.turn = !t.straight;
				Add(in);
				AppendLaneEnd(nl);
				s.tailLane = nx; s.tailIsExit = nl.exit;
			}
		}

		float RemainingLength()
		{
			if (s.routeCount < 2) { return 0.f; }
			const int i0 = ClampI(s.wi, 0, s.routeCount - 2);
			const Vec3 a = R(i0).p, ab = R(i0 + 1).p - a; const float len = Length(ab);
			const float along = len > 0.01f ? Clamp(Dot(car.position - a, ab / len), 0.f, len) : 0.f;
			float d = len - along;
			for (int i = i0 + 1; i < s.routeCount - 1; i++) { d += Distance(R(i).p, R(i + 1).p); }
			return d;
		}
		void Advance(Vec3 pos)
		{
			while (s.wi < s.routeCount - 2)
			{
				const Vec3 a = R(s.wi).p, ab = R(s.wi + 1).p - a;
				const float t = Dot(pos - a, ab) / Max(0.01f, SqrMagnitude(ab));
				if (t <= 1.f) { break; }
				s.wi++;
				const WP wp = R(s.wi);

				if (wp.clearJunction) { if (s.holding >= 0 && Long()) { s.releaseAt = s.travelled + car.length * 0.5f; } else { ReleaseJunction(); } }
				if (wp.exitEnd) { s.recycleRequested = true; }
			}
			if (s.wi >= s.routeCount - 2 && s.routeCount >= 2)
			{
				const WP last = R(s.routeCount - 1);
				if (last.exitEnd && Dot(pos - last.p, last.p - R(s.routeCount - 2).p) > -4.f) { s.recycleRequested = true; }
			}
			if (s.wi > 24)
			{
				const int drop = s.wi - 2;
				for (int i = drop; i < s.routeCount; i++) { R(i - drop) = R(i); }
				s.routeCount -= drop; s.wi = 2;
			}
		}

		Vec3 PointAhead(Vec3 pos, float dist, Vec3& dir)
		{
			int i = MinI(s.wi, s.routeCount - 2);
			Vec3 a = R(i).p, b = R(i + 1).p, ab = b - a;
			float len = Length(ab); dir = len > 0.01f ? ab / len : car.Forward();
			float along = Clamp(Dot(pos - a, dir), 0.f, len) + dist;
			while (along > len && i < s.routeCount - 2)
			{
				along -= len; i++;
				a = R(i).p; b = R(i + 1).p; ab = b - a; len = Length(ab); if (len > 0.01f) { dir = ab / len; }
			}
			Vec3 p = a + dir * Min(along, len + 20.f);
			if (Abs(s.bypass) > 0.01f) { p += Cross(kUp, dir) * s.bypass; }
			return p;
		}

		void ReleaseJunction()
		{
			if (s.holding >= 0) { w.ReleaseJunction(s.holding); }
			s.holding = -1; s.releaseAt = 0.f;
		}

		bool ExitBlocked(int stopIndex, int& exitLane)
		{
			int j = -1; exitLane = -1;
			for (int k = stopIndex + 1; k < s.routeCount && k < stopIndex + 16; k++) { if (R(k).clearJunction) { j = k; break; } }
			if (j < 0 || j + 1 >= s.routeCount) { return false; }
			exitLane = R(j).lane;
			const Vec3 exit = R(j).p; Vec3 dir = R(j + 1).p - exit; dir.y = 0.f;
			if (SqrMagnitude(dir) < 0.01f) { return false; }
			dir = Normalized(dir);
			const float myLen = car.length, need = myLen + 3.5f;
			const float laneLen = R(j).lane >= 0 && R(j).lane < map::LaneCount ? Lane(R(j).lane).len : 200.f;
			const bool shortLane = laneLen < 45.f; float used = 0.f;
			for (int i = 0, n = w.CarCount(); i < n; i++)
			{
				const OtherCar o = w.Car(i);
				if (o.id == car.id || !o.active) { continue; }
				if (Abandoned(o)) { continue; }
				Vec3 rel = o.position - exit; rel.y = 0.f;
				const float along = Dot(rel, dir);
				if (SqrMagnitude(rel - dir * along) > 2.f * 2.f) { continue; }
				if (shortLane && along > -12.f && along < laneLen + 2.f) { used += o.length + 2.2f; }
				if (o.speedMs < 1.5f && along > -2.f && along < need + o.length * 0.5f) { return true; }
			}
			return shortLane && laneLen - used < myLen + 2.2f;
		}

		struct StepResult { bool drives = false; Input input{}; };
		StepResult Step(float dt)
		{
			StepResult r;
			if (!s.enabled || s.routeCount < 2 || car.destroyed || car.hasDriver) { return r; }
			if (!car.aiControlled) { Disable(); return r; }
			const Vec3 pos = car.position;
			s.travelled += Distance(pos, s.lastPos); s.lastPos = pos;
			if (s.mode == DriverMode::Panic && now > s.panicUntil) { s.mode = DriverMode::Cruise; }
			r.drives = true;
			if (s.mode == DriverMode::Frozen)
			{
				r.input = { 0.f, 0.f, true, false };
				if (now > s.frozenUntil) { s.mode = DriverMode::Panic; }
				return r;
			}
			Advance(pos);
			Extend();
			const int ln = R(MinI(s.wi + 1, s.routeCount - 1)).lane;
			if (ln != s.curLane) { s.prevLane = s.curLane; s.curLane = ln; }

			Vec3 segDir{};
			const Vec3 onRoute = PointAhead(pos, 0.f, segDir);
			Vec3 off = pos - onRoute; off.y = 0.f;
			if ((SqrMagnitude(off) > 9.f * 9.f || (Dot(car.Forward(), segDir) < -0.5f && car.speedMs < 2.f && SqrMagnitude(off) > 9.f)) && now > s.nextRelocalize)
			{ s.nextRelocalize = now + 2.f; Relocalize(); }
			r.input = FollowRoute(dt, pos, PanicFactor(), s.mode == DriverMode::Panic);
			return r;
		}
		constexpr float PanicFactor() const { return s.mode == DriverMode::Panic ? 1.9f : 1.f; }

		Input FollowRoute(float dt, Vec3 pos, float speedFactor, bool rude)
		{
			const float v = car.speedMs;

			s.thinkClock -= dt;
			if (s.thinkClock <= 0.f) { s.thinkClock = 0.1f + w.Value() * 0.03f; Sense(pos, v); }
			else if (s.leadDist < 900.f) { s.leadDist = Max(0.f, s.leadDist - Max(0.f, v - s.leadSpeed) * dt); }

			OtherCar lead{}; const bool hasLead = s.leadCar != kNoEntity && w.FindCar(s.leadCar, lead);
			ForeignBody foreign{}; const bool hasForeign = s.leadForeign != kNoEntity && w.FindForeign(s.leadForeign, foreign);

			const float aDec = rude ? 5.5f : 2.7f;
			float vDes = 60.f; s.why = Why::None;
			float dist = 0.f;
			const int i0 = MinI(s.wi, s.routeCount - 2);
			Vec3 unused{};
			Vec3 prev = PointAhead(pos, 0.f, unused);
			bool stoppedForJunction = false;
			for (int i = i0 + 1; i < s.routeCount && dist < 75.f; i++)
			{
				dist += Distance(prev, R(i).p); prev = R(i).p;
				const WP wp = R(i);

				const float vm = wp.vmax * (wp.turn ? Min(speedFactor, kTurnHurry) : speedFactor);
				if (wp.stopLine && !rude && wp.junction >= 0 && s.holding != wp.junction)
				{

					bool granted = false;

					const bool deadLead = hasLead && Abandoned(lead);
					const bool first = deadLead || (s.leadDist > dist + 1.5f && (s.leadDist > dist + 18.f || s.leadSpeed > 2.f));

					bool crossingHold = false; int exitLane = -1;
					if (first && s.holding < 0 && dist < 16.f + v * 1.2f && !ExitBlocked(i, exitLane))
					{

						if (w.ForeignCrossing(wp.junction, car.Forward(), !wp.straightAhead)) { crossingHold = true; }

						else { granted = exitLane >= 0 && w.RequestJunction(wp.junction, wp.lane, exitLane, car.Forward()); }
						if (granted) { s.holding = wp.junction; s.holdSince = now; }
					}
					if (!granted)
					{

						const float d = Max(0.f, dist - Max(2.2f, car.length * 0.5f - 0.1f));
						vDes = Min(vDes, Sqrt(2.f * aDec * d));
						stoppedForJunction = true;
						s.why = crossingHold ? Why::JunctionCrossing : (w.IsRed(wp.junction, car.Forward()) ? Why::JunctionRed : Why::Junction);
						break;
					}
				}
				vDes = Min(vDes, Sqrt(vm * vm + 2.f * aDec * dist));
			}
			{ const WP w0 = R(MinI(i0 + 1, s.routeCount - 1)); vDes = Min(vDes, w0.vmax * (w0.turn ? Min(speedFactor, kTurnHurry) : speedFactor)); }
			if (s.speedCap < vDes) { vDes = s.speedCap; }

			const float halfLen = car.length * 0.5f;
			bool blockedByCar = false;
			if (s.leadDist < 900.f)
			{
				const float gap = s.leadDist + s.leadReach - halfLen;
				const float want = 1.5f + v * (rude ? 0.35f : 0.75f) * s.headway;
				float vLead = Max(0.f, s.leadSpeed) + (gap - want) * 0.9f;
				if (gap < 0.9f) { vLead = 0.f; }
				if (vLead < vDes) { s.why = hasLead ? Why::Car : (s.leadCrossing ? Why::GivingWay : Why::VehicleNotMine); }
				vDes = Min(vDes, Max(0.f, vLead));
				blockedByCar = s.leadSpeed < 0.6f && gap < 7.f;
			}
			bool edgePast = false;
			if (s.pedDist < 900.f)
			{
				const float gap = s.pedDist - halfLen - 1.8f;
				float vp = gap < 1.0f ? 0.f : Sqrt(2.f * 4.f * gap);

				if (!s.bodyAhead && s.pedWait > 3.f && s.pedLateral > car.width * 0.5f - 0.2f) { vp = Max(vp, 1.4f); edgePast = true; }
				if (vp < vDes) { s.why = s.bodyAhead ? Why::Body : Why::Person; }
				vDes = Min(vDes, vp);
			}
			s.pedWait = s.pedDist < 900.f && v < 0.6f ? s.pedWait + dt : Max(0.f, s.pedWait - dt * 1.5f);
			if (s.pedNearDist < 900.f)
			{

				const float gap = s.pedNearDist - halfLen - 1.0f;
				const float vp = Max(2.6f, gap <= 0.f ? 0.f : Sqrt(2.f * 3.f * gap));
				if (vp < vDes) { s.why = Why::PersonNear; }
				vDes = Min(vDes, vp);
			}
			if (Abs(s.bypass) > 0.3f) { vDes = Min(vDes, 5.5f); }
			if (now < s.passOverUntil && vDes > 2.2f) { vDes = 2.2f; s.why = Why::EasingOver; }
			if (now < s.shoveUntil && vDes > 1.0f) { vDes = 1.0f; s.why = Why::PushingPast; }
			const PlayerInfo player = w.Player();
			if (!rude && v < 5.f && player.exists && !player.inVehicle)
			{
				const Vec3 lp = car.ToLocal(player.position);
				if (Abs(lp.x) < car.width * 0.5f + 1.5f && Abs(lp.z) < halfLen + 1.2f && Abs(lp.y) < 2.5f) { vDes = 0.f; s.why = Why::PlayerAtDoor; }
			}

			const bool blocked = v < 0.7f && vDes < 0.7f && !stoppedForJunction && (blockedByCar || s.pedDist < 900.f);
			s.blockedTime = blocked ? s.blockedTime + dt : Max(0.f, s.blockedTime - dt * 2.f);
			bool horn = false;
			if ((s.blockedTime > 2.8f || s.pedWait > 2.5f) && now > s.nextHorn) { s.hornUntil = now + w.Range(0.35f, 0.9f); s.nextHorn = now + w.Range(2.5f, 5.f); }
			if (now < s.hornUntil) { horn = true; }

			const bool deadCar = hasLead && Abandoned(lead);
			const bool deadObstacle = deadCar || (hasLead && lead.driverIsPlayer && s.blockedTime > 8.f);

			const bool foreignStill = hasForeign && !s.leadCrossing && Abs(s.leadSpeed) < 0.5f;
			const bool foreignDown = foreignStill && foreign.upY < 0.7f;
			s.obstacleWait = v < 0.6f && blockedByCar && (deadCar || foreignStill) ? s.obstacleWait + dt : Max(0.f, s.obstacleWait - dt * 2.f);
			const float hurry = rude ? 0.35f : 1.f;
			if (blockedByCar && foreignStill)
			{

				if (s.obstacleWait > (foreignDown ? kDownStepAfter : (stoppedForJunction ? 45.f : 20.f)) * hurry && now > s.nextSidestep)
				{
					s.nextSidestep = now + 0.6f; const bool fresh = s.bypassTarget == 0.f;
					if (Sidestep(pos, s.foreignLo, s.foreignHi, s.leadDist, 9.f)) { s.blockedTime = 0.f; s.obstacleWait = 0.f; if (fresh) { s.steppedRound++; } }
					else if (s.obstacleWait > (foreignDown ? kDownPushAfter : 70.f) * hurry && foreign.mass < 600.f) { s.shoveUntil = now + 6.f; s.obstacleWait = 0.f; s.blockedTime = 0.f; s.pushedPast++; }
				}
			}
			else if (blockedByCar && s.bypassTarget == 0.f && ((s.blockedTime > 5.5f && deadObstacle) || (deadCar && s.obstacleWait > 5.5f * hurry)))
			{
				if (BypassClear(pos, -3.1f)) { s.bypassTarget = -3.1f; s.bypassLeft = s.leadDist + car.length + 12.f; s.blockedTime = 0.f; s.obstacleWait = 0.f; }
			}

			else if (s.bodyAhead && s.pedDist < 900.f)
			{
				if (now > s.nextSidestep)
				{
					s.nextSidestep = now + 0.5f; const bool fresh = s.bypassTarget == 0.f;
					const float waited = Max(s.pedWait, w.Lying().For(s.pedLyingKey, v < 1.f, now));
					if (waited > kBodyStepAfter * hurry)
					{
						if (s.pedWait < 15.f * hurry && Sidestep(pos, s.bodyLo, s.bodyHi, s.pedDist, 4.f)) { s.blockedTime = 0.f; if (fresh) { s.steppedRound++; } }

						else if (waited > kBodyEaseAfter * hurry && s.pedDist - halfLen < 6.f) { s.passOverUntil = now + 7.f; s.blockedTime = 0.f; s.pedWait = 0.f; s.easedOver++; }
					}
				}
			}

			else if (s.pedDist < 900.f && s.bypassTarget == 0.f && s.pedWait > 8.f)
			{
				if (BypassClear(pos, -3.1f)) { s.bypassTarget = -3.1f; s.bypassLeft = s.pedDist + car.length + 8.f; s.blockedTime = 0.f; s.pedWait = 0.f; }
			}

			else if (edgePast && s.bypassTarget == 0.f)
			{
				s.bypassTarget = s.pedSide > 0.f ? -0.7f : 0.5f; s.bypassLeft = s.pedDist + car.length + 1.5f;
			}

			else if (rude && s.blockedTime > 0.5f && blockedByCar && !s.leadCrossing && s.bypassTarget == 0.f)
			{
				if (BypassClear(pos, -3.1f)) { s.bypassTarget = -3.1f; s.bypassLeft = s.leadDist + car.length + 14.f; s.blockedTime = 0.f; }
			}
			if (s.bypassTarget != 0.f)
			{
				s.bypassLeft -= v * dt;

				if (s.bypassLeft <= 0.f) { if (rude && !BypassClear(pos, 0.f, 13.f)) { s.bypassLeft = 6.f; } else { s.bypassTarget = 0.f; } }
			}
			s.bypass = MoveTowards(s.bypass, s.bypassTarget, 1.6f * dt);
			if (s.holding >= 0 && s.releaseAt > 0.f && s.travelled >= s.releaseAt) { ReleaseJunction(); }
			if (s.holding >= 0 && now - s.holdSince > (Long() ? 24.f : 14.f)) { ReleaseJunction(); }

			bool mutual = v < 0.5f && hasLead && lead.aiControlled && lead.speedMs < 0.5f && now >= s.reverseUntil;
			OtherDriver other{};
			if (mutual) { mutual = w.DriverOf(lead.id, other) && other.leadCar == car.id; if (mutual) { s.standOff += dt; s.standOffWith = lead.id; } }
			if (!mutual) { s.standOff = Max(0.f, s.standOff - dt * 2.f); }
			if (s.standOff > 5.f && s.standOffWith != kNoEntity && w.DriverOf(s.standOffWith, other))
			{
				const float mine = RouteOffset(), theirs = other.routeOffset;
				if ((mine > theirs + 0.3f || (Abs(mine - theirs) <= 0.3f && car.instanceId < other.instanceId)) && RoomBehind(3.2f))
				{

					Vec3 d3{}; const Vec3 toLane = PointAhead(pos, 3.f, d3) - pos; const float side = Dot(toLane, car.Right());
					s.reverseUntil = now + 2.4f; s.reverseSteer = side > 0.f ? -1.f : 1.f; s.nextRelocalize = now + 2.5f; s.standOff = 0.f; s.stuckCount++;
				}
			}

			s.stillTime = v < 0.4f ? s.stillTime + dt : 0.f;
			return Output(dt, pos, v, vDes, rude ? 1.f : 0.62f, horn);
		}

		Input Output(float dt, Vec3 pos, float v, float vDes, float maxThrottle, bool horn)
		{
			float ld = Max(Clamp(3.6f + v * 0.55f, 4.f, 16.f), car.length * 0.8f);

			if (RouteSpeedLimit() < 6.5f && v < 8.f) { ld = Max(Clamp(2.4f + v * 0.35f, 2.8f, 4.2f), car.length * 0.62f); }
			Vec3 unused{};
			const Vec3 target = PointAhead(pos, ld, unused);
			return DriveOut(dt, v, vDes, SteerTo(target), maxThrottle, horn);
		}

		float SteerTo(Vec3 target)
		{
			const Vec3 local = car.ToLocal(target);
			const float d2 = local.x * local.x + local.z * local.z;
			if (d2 < 0.5f) { return s.lastSteer; }
			const float curvature = 2.f * local.x / d2;
			float deltaDeg = Atan(car.wheelbase * curvature) * kRad2Deg;
			if (local.z < 0.f) { deltaDeg = Sign(local.x) * 40.f; }
			return Clamp(deltaDeg / Max(4.f, car.steerLockDeg), -1.f, 1.f);
		}

		Input DriveOut(float dt, float v, float vDes, float steer, float maxThrottle, bool horn)
		{

			if (now < s.reverseUntil)
			{
				const float back = Max(0.f, -car.speedKmh / 3.6f);
				if (!RoomBehind(0.9f + back * 0.7f))
				{
					s.reverseUntil = 0.f; s.lastSteer = 0.f; s.cmdThrottle = 0.f;
					return { 0.f, 0.f, true, false };
				}
				const float rthr = back > kReverseMs ? 0.f : -0.8f;
				s.lastSteer = s.reverseSteer; s.cmdThrottle = rthr;
				return { rthr, s.reverseSteer, false, false };
			}
			float thr = 0.f; bool hb = false;
			const float e = vDes - v;
			if (vDes < 0.2f && v < 0.7f) { thr = 0.f; hb = true; }
			else if (e >= 0.f) { thr = Clamp(e * 0.45f + 0.04f, 0.f, maxThrottle); }
			else { thr = car.speedKmh > 3.f ? Clamp(e * 0.55f, -1.f, -0.03f) : 0.f; }
			if (thr > 0.25f && v < 0.35f) { s.stuckTime += dt; } else { s.stuckTime = Max(0.f, s.stuckTime - dt); }
			if (s.stuckTime > 2.2f)
			{
				s.stuckTime = 0.f;
				if (RoomBehind(3.2f))
				{
					s.stuckCount++;
					s.reverseUntil = now + 1.3f; s.reverseSteer = -Sign(steer == 0.f ? w.Value() - 0.5f : steer);
				}
			}
			s.lastSteer = steer; s.cmdThrottle = thr;
			return { thr, steer, hb, horn };
		}

		bool RoomBehind(float need)
		{
			const float half = car.length * 0.5f, wd = car.width * 0.5f + 0.4f;
			for (int i = 0, n = w.CarCount(); i < n; i++)
			{
				const OtherCar o = w.Car(i);
				if (o.id == car.id || !o.active) { continue; }
				const Vec3 lp = car.ToLocal(o.position);
				const float reach = o.length * 0.5f;
				const float closing = Max(0.f, Dot(o.velocity, car.Forward())) * 2.f;
				if (lp.z < -half + 0.5f && lp.z > -(half + need + reach + closing) && Abs(lp.x) < wd + o.width * 0.5f) { return false; }
			}

			const Vec3 c = car.ToWorld({ 0.f, 0.95f, -(half + 0.2f + need * 0.5f) });
			return !w.SolidBehind(c, { car.width * 0.5f + 0.1f, 0.5f, need * 0.5f }, car.rotation);
		}

		Samples FillSamples(Vec3 pos, float look, float offset)
		{
			Samples sm;
			const float start = car.length * 0.5f - 0.4f;
			sm.n = ClampI(CeilToInt((look - start) / 2.1f), 3, kSamples);
			const float saved = s.bypass; s.bypass = offset;
			for (int k = 0; k < sm.n; k++)
			{
				const float d = start + (look - start) * static_cast<float>(k) / static_cast<float>(sm.n - 1);
				Vec3 unused{};
				sm.p[static_cast<std::size_t>(k)] = PointAhead(pos, d, unused) + kUp * 0.5f; sm.d[static_cast<std::size_t>(k)] = d;
			}
			s.bypass = saved;
			return sm;
		}
		static float DistPointSeg(Vec3 p, Vec3 a, Vec3 b)
		{
			const Vec3 ab = b - a; const float t = Clamp01(Dot(p - a, ab) / Max(0.0001f, SqrMagnitude(ab)));
			Vec3 q = a + ab * t; q -= p; q.y = 0.f;
			return Length(q);
		}

		void Sense(Vec3 pos, float v)
		{
			const float look = Max(10.f, v * 2.1f + 8.f);
			const Samples sm = FillSamples(pos, look, s.bypass);
			const int n = sm.n;
			const auto P = [&sm](int k) { return sm.p[static_cast<std::size_t>(k)]; };
			const auto D = [&sm](int k) { return sm.d[static_cast<std::size_t>(k)]; };
			s.leadDist = 999.f; s.leadSpeed = 0.f; s.leadCar = kNoEntity;
			const float myHalf = car.width * 0.5f;
			for (int i = 0, count = w.CarCount(); i < count; i++)
			{
				const OtherCar o = w.Car(i);
				if (o.id == car.id || !o.active) { continue; }
				const Vec3 op = o.position;
				if (SqrMagnitude(op - pos) > (look + 6.f) * (look + 6.f)) { continue; }
				const float oh = o.length * 0.5f - 0.3f;
				const Vec3 a = op - o.forward * oh, b = op + o.forward * oh;
				const float reach = myHalf + o.width * 0.5f + 0.3f;
				for (int k = 0; k < n; k++)
				{
					if (D(k) - reach >= s.leadDist) { break; }
					if (DistPointSeg(P(k), a, b) < reach)
					{

						const Vec3 ab = b - a; const float tt = Clamp01(Dot(P(k) - a, ab) / Max(0.0001f, SqrMagnitude(ab)));
						const Vec3 q = a + ab * tt;
						const Vec3 ahead = k + 1 < n ? Normalized(P(k + 1) - P(k)) : car.Forward();
						Vec3 toQ = q - pos; toQ.y = 0.f;
						const float along = Max(0.f, Min(D(k) + reach, Dot(toQ, ahead) > 0.f ? Length(toQ) : 0.f));
						const bool crosswise = Abs(Dot(o.forward, ahead)) < 0.5f;
						if (along < s.leadDist)
						{
							s.leadDist = along; s.leadCar = o.id; s.leadReach = -(crosswise ? o.width * 0.5f : 0.3f);
							s.leadSpeed = Dot(o.velocity, ahead);
						}
						break;
					}
				}
			}

			s.leadForeign = kNoEntity; s.leadCrossing = false;
			if (now >= s.shoveUntil)
			{
				const float rad = myHalf + 0.05f;
				for (int k = 0; k + 1 < n && s.leadForeign == kNoEntity; k++)
				{
					if (D(k) >= s.leadDist) { break; }
					const Vec3 sa = P(k) + kUp * 0.35f, sb = P(k + 1) + kUp * 0.35f;
					std::array<VehicleHit, 24> hits{};
					const int hc = w.OverlapVehicles(sa, sb, rad, hits.data(), 24);
					if (hc == 0) { continue; }
					Vec3 seg = sb - sa; seg.y = 0.f; const float segLen = Length(seg); const Vec3 dir = segLen > 0.01f ? seg / segLen : car.Forward();
					EntityId nearest = kNoEntity; float nearAlong = 999.f;
					for (int h = 0; h < hc; h++)
					{
						const VehicleHit& c = hits[static_cast<std::size_t>(h)];
						if (c.body == kNoEntity || c.body == car.id || c.trafficCar) { continue; }
						Vec3 rel = c.closestToStart - sa; rel.y = 0.f;
						const float along = D(k) + Clamp(Dot(rel, dir), 0.f, segLen);
						if (along < nearAlong) { nearAlong = along; nearest = c.body; }
					}
					if (nearest == kNoEntity || nearAlong >= s.leadDist) { continue; }
					ForeignBody fb{}; w.FindForeign(nearest, fb);
					s.leadDist = nearAlong; s.leadCar = kNoEntity; s.leadSpeed = Dot(fb.velocity, dir); s.leadForeign = nearest;

					s.leadReach = fb.upY < 0.7f ? -1.8f : 0.f;

					Vec3 wdir{}; const Vec3 wp = PointAhead(pos, nearAlong, wdir);
					s.foreignLo = 999.f; s.foreignHi = -999.f;
					std::array<Box, 16> boxes{};
					const int bc = w.ForeignBoxes(nearest, boxes.data(), 16);
					for (int i = 0; i < bc; i++)
					{
						const Box& fbx = boxes[static_cast<std::size_t>(i)]; const Vec3 fr = fbx.center - wp;
						const float sd = wdir.z * fr.x - wdir.x * fr.z, e = Abs(wdir.z) * fbx.extents.x + Abs(wdir.x) * fbx.extents.z;
						if (sd - e < s.foreignLo) { s.foreignLo = sd - e; }
						if (sd + e > s.foreignHi) { s.foreignHi = sd + e; }
					}
				}
			}

			const int fcount = w.ForeignCount();
			if (fcount > 0)
			{
				const float vme = Max(v, 3.f), reach2 = (look + 18.f) * (look + 18.f), rr = (myHalf + 1.6f) * (myHalf + 1.6f);
				for (int i = 0; i < fcount; i++)
				{
					const ForeignBody frb = w.Foreign(i);
					if (frb.id == kNoEntity || frb.id == car.id) { continue; }
					const Vec3 fp = frb.centerOfMass; Vec3 d0 = fp - pos;
					if (Abs(d0.y) > 3.f) { continue; }
					d0.y = 0.f; if (SqrMagnitude(d0) > reach2) { continue; }
					Vec3 fv = frb.velocity; fv.y = 0.f; const float sp = Length(fv);
					if (sp < 1.2f) { continue; }
					const Vec3 fdir = fv / sp;

					if (Dot(d0, car.Forward()) < 1.f && Dot(fdir, car.Forward()) > 0.3f) { continue; }
					for (int k = 0; k < n; k++)
					{
						if (D(k) - 2.2f >= s.leadDist) { break; }
						const float tk = D(k) / vme; if (tk > 3.4f) { break; }
						Vec3 ahead = k + 1 < n ? P(k + 1) - P(k) : P(k) - P(k - 1); ahead.y = 0.f;
						if (Abs(Dot(fdir, Normalized(ahead))) > 0.8f) { continue; }
						Vec3 toS = P(k) - fp; toS.y = 0.f;
						const float tc = Clamp(Dot(toS, fdir) / sp, Max(0.f, tk - 0.6f), tk + 1.6f);
						Vec3 q = fp + fv * tc - P(k); q.y = 0.f;
						if (SqrMagnitude(q) > rr) { continue; }
						const float along = Max(0.f, D(k) - 2.2f);
						if (along < s.leadDist)
						{
							if (now > s.gaveWayUntil) { s.gaveWay++; }
							s.gaveWayUntil = now + 2.f;
							s.leadDist = along; s.leadCar = kNoEntity; s.leadReach = 0.f; s.leadSpeed = 0.f; s.leadForeign = frb.id; s.leadCrossing = true;
						}
						break;
					}
				}
			}

			s.pedDist = 999.f; s.pedNearDist = 999.f; s.bodyAhead = false; s.pedCol = kNoEntity; s.pedLyingKey = kNoEntity; s.bodyLo = 999.f; s.bodyHi = -999.f;
			const bool easingOver = now < s.passOverUntil;
			const float inner = myHalf + 0.15f, outer = myHalf + 1.5f, kerbY = pos.y + 0.09f;
			for (int k = 0; k + 1 < n; k++)
			{
				if (D(k) >= s.pedDist) { break; }
				const Vec3 sa = P(k), sb = P(k + 1);
				std::array<PersonHit, 24> hits{};
				const int hc = w.OverlapPeople(sa, sb, outer, hits.data(), 24);
				if (hc == 0) { continue; }
				Vec3 seg = sb - sa; seg.y = 0.f; const float segLen = Length(seg); const Vec3 dir = segLen > 0.01f ? seg / segLen : car.Forward();
				for (int h = 0; h < hc; h++)
				{
					const PersonHit& c = hits[static_cast<std::size_t>(h)];
					if (c.collider == kNoEntity) { continue; }
					if (c.hasBody && (c.bodyIsMine || c.bodyOnVehicleLayer)) { continue; }
					const bool body = c.ragdollLayer;
					if (body && (!c.hasBody || c.kinematic)) { continue; }
					const Box& bb = c.bounds;
					Vec3 rel = bb.center - sa; rel.y = 0.f;
					const float along = Clamp(Dot(rel, dir), 0.f, segLen);
					const Vec3 off = rel - dir * along;
					const float lateral = Length(off) - Min(bb.extents.x, bb.extents.z);
					const float d = D(k) + along;
					if (body)
					{

						const float sd = dir.z * off.x - dir.x * off.z, e = Abs(dir.z) * bb.extents.x + Abs(dir.x) * bb.extents.z;
						if (sd - e < s.bodyLo) { s.bodyLo = sd - e; }
						if (sd + e > s.bodyHi) { s.bodyHi = sd + e; }
						if (easingOver) { if (lateral < inner + 0.4f) { w.PassOver(c.collider, 4.f); } continue; }
					}
					if (lateral < inner)
					{
						if (d < s.pedDist) { s.pedDist = d; s.bodyAhead = body; s.pedLateral = lateral; s.pedSide = Cross(dir, off).y >= 0.f ? 1.f : -1.f; s.pedCol = c.collider; s.pedLyingKey = c.lyingKey; }
					}
					else if (lateral < outer && bb.center.y - bb.extents.y < kerbY && d < s.pedNearDist) { s.pedNearDist = d; }
				}
			}
		}

		bool Sidestep(Vec3 pos, float lo, float hi, float dist, float beyond)
		{
			if (hi < lo) { return false; }
			const float half = car.width * 0.5f + 0.45f;
			const float left = s.bypass + lo - half, right = s.bypass + hi + half;
			const float ahead = Max(12.f, dist + car.length + 10.f);
			const bool leftOk = left > -4.6f && BypassClear(pos, left, ahead);
			const bool rightOk = right < 1.05f && (!leftOk || right < -left - 0.4f) && BypassClear(pos, right, ahead);
			if (!leftOk && !rightOk) { return false; }
			float pick = rightOk ? right : left;
			if (Abs(pick) < 0.05f) { pick = pick < 0.f ? -0.05f : 0.05f; }

			if (Abs(pick - s.bypass) > 0.9f && dist - car.length * 0.5f < 4.5f && car.speedMs < 0.6f && now >= s.reverseUntil + 3.f && RoomBehind(3.2f))
			{ s.reverseUntil = now + 1.2f; s.reverseSteer = pick < s.bypass ? 1.f : -1.f; }
			s.bypassTarget = pick; s.bypassLeft = dist + car.length * 0.5f + beyond;
			return true;
		}

		bool BypassClear(Vec3 pos, float offset, float ahead = 34.f)
		{
			const Samples sm = FillSamples(pos, ahead, offset);
			const int n = sm.n;
			const auto P = [&sm](int k) { return sm.p[static_cast<std::size_t>(k)]; };
			const float myHalf = car.width * 0.5f;
			for (int i = 0, count = w.CarCount(); i < count; i++)
			{
				const OtherCar o = w.Car(i);
				if (o.id == car.id || !o.active || o.id == s.leadCar) { continue; }
				const Vec3 op = o.position;
				if (SqrMagnitude(op - pos) > 60.f * 60.f) { continue; }
				const float oh = o.length * 0.5f;
				const Vec3 a = op - o.forward * oh, b = op + o.forward * oh;

				const Vec3 fut = o.velocity * 3.f;
				for (int k = 0; k < n; k++) { if (DistPointSeg(P(k), a, b) < myHalf + 1.4f || DistPointSeg(P(k), a + fut, b + fut) < myHalf + 1.6f) { return false; } }
			}

			for (int i = 0, count = w.ForeignCount(); i < count; i++)
			{
				const ForeignBody frb = w.Foreign(i);
				if (frb.id == kNoEntity || frb.id == s.leadForeign) { continue; }
				const Vec3 fp = frb.position;
				if (SqrMagnitude(fp - pos) > 60.f * 60.f || Abs(fp.y - pos.y) > 3.f) { continue; }
				const Vec3 fut = frb.velocity * 3.f;
				for (int k = 0; k < n; k++) { if (DistPointSeg(P(k), fp, fp) < myHalf + 1.7f || DistPointSeg(P(k), fp + fut, fp + fut) < myHalf + 1.7f) { return false; } }
			}
			const PlayerInfo player = w.Player();
			if (player.exists && !player.dead && !player.drivesTrafficCar && Abs(player.position.y - pos.y) < 3.f)
			{
				for (int k = 0; k < n; k++) { if (DistPointSeg(P(k), player.position, player.position) < myHalf + 1.2f) { return false; } }
			}
			const Vec3 chest = kUp * 0.9f;
			for (int k = 0; k < n - 1; k += 2)
			{
				const int e = MinI(k + 2, n - 1);
				if (w.WalkersIn(P(k) + chest, P(e) + chest, myHalf + 0.6f)) { return false; }
			}
			return true;
		}
	};
}

#pragma once

#include "ph/MiamiMap.h"

#include <array>

namespace ph::heat
{

	struct Config
	{
		std::array<float, 5> thresholds = { 15.f, 45.f, 110.f, 200.f, 320.f };
		std::array<float, 6> clearTime = { 0.f, 12.f, 20.f, 30.f, 40.f, 50.f };
		std::array<int, 6> footByLevel = { 0, 2, 4, 5, 7, 9 };
		std::array<int, 6> carsByLevel = { 0, 0, 1, 2, 3, 4 };
		std::array<float, 6> accuracyByLevel = { 0.f, 0.7f, 0.85f, 1.f, 1.15f, 1.3f };
		std::array<int, 6> longGunsByLevel = { 0, 0, 0, 2, 2, 1 };
		std::array<int, 6> swatByLevel = { 0, 0, 0, 0, 4, 8 };
		int swatSquad = 4;
		float heliSeeRange = 110.f, heliDisguisedRange = 40.f;

		std::array<float, 6> dwellByLevel = { 0.f, 3.f, 5.f, 8.f, 60.f, 0.f };
		int copsDownForFive = 3; float copsDownDwell = 12.f;
		float swatDelay = 25.f;
		float seeRangeFoot = 55.f, seeRangeCar = 50.f, disguisedRange = 15.f;
		float dispatchGap = 5.f, responseGrace = 14.f;
		bool complianceClears = true;
		bool arrestAtOne = true;
		float bustReach = 1.9f, bustHold = 0.9f;
		int bustFineMin = 60, bustFineMax = 240;
	};

	constexpr float Points(CrimeType t)
	{
		switch (t)
		{
		case CrimeType::Gunfire: return 16.f;
		case CrimeType::Assault: return 20.f;
		case CrimeType::Murder: return 45.f;
		case CrimeType::CarTheft: return 22.f;
		case CrimeType::HitAndRun: return 26.f;
		case CrimeType::CopAssault: return 55.f;
		case CrimeType::CopMurder: return 90.f;
		case CrimeType::Explosion: return 70.f;
		default: return 6.f;
		}
	}

	constexpr int MinLevel(CrimeType t)
	{
		switch (t)
		{
		case CrimeType::Murder: case CrimeType::CopAssault: return 2;
		case CrimeType::CopMurder: case CrimeType::Explosion: return 3;
		default: return 0;
		}
	}

	namespace detail
	{
		template <class A> constexpr auto At(const A& a, int i) { return a[static_cast<std::size_t>(i)]; }
	}

	struct Pending { int id = 0; CrimeType type = CrimeType::Gunfire; Vec3 pos{}; float points = 0, time = 0; int witnesses = 0, minLevel = 0; };

	inline constexpr int kMaxPending = 24, kMaxPoliceCars = 32;

	struct Events
	{
		int heatUp = 0;
		int heatClear = 0;
		bool letOff = false;
		bool bustStarted = false;
		bool spectacle = false;
		bool disguisedNow = false;
	};

	struct State
	{

		int level = 0; float points = 0; bool searching = false; float evade = 0; Vec3 lkp{}, lkVel{}; bool fireAllowed = false, disguised = false;
		bool copsSeePlayer = false;
		std::array<EntityId, kMaxPoliceCars> policeCars{}; int policeCarCount = 0;
		EntityId heli = kNoEntity;

		float heliRetry = 0; Vec3 unnoticedTheft{}; float unnoticedTheftTime = -99.f;
		std::array<Pending, kMaxPending> pending{}; int pendingCount = 0;
		int nextCrimeId = 1;
		float tick = 0, dispatchTimer = 0, graceUntil = 0, lastCrewTime = -99.f, lastGunCrime = -99.f, lastVictimTime = -99.f, lastReckless = -99.f, comply = 0, fleeTimer = 0, lastRoadblock = -99.f, lastSpectacle = 0;
		EntityId lastVictim = kNoEntity; CrimeType lastVictimType = CrimeType::Gunfire;
		bool arrived = false, fireL1 = false, deadHandled = false; float nearestCop = 999.f;
		float bustT = 0; bool busting = false; EntityId nearestCopRef = kNoEntity;
		float levelSince = -999.f, level4Since = -999.f, lastBlastTime = -99.f; Vec3 lastBlastPos{}; int copsDown = 0;
		bool qaHoldArrest = false;
		bool qaCivilWitness = false;
		EntityId roadblockUnit = kNoEntity;
		float lastShout = -99.f;
		NetRandom rng{ 4242 };

		int bustStage = 0; float bustWait = 0;
		Events events{};
	};

	struct Player
	{
		bool exists = false, dead = false, inVehicle = false;
		bool armed = false;
		bool aiming = false;
		Vec3 position{};
		Vec3 velocity{};
		Vec3 forward = kForward;

		constexpr Vec3 Chest() const { return position + Vec3{ 0.f, inVehicle ? 0.9f : 1.25f, 0.f }; }
		bool InBackAlley() const { return map::District(position) == std::string_view("BACK ALLEY"); }
	};

	constexpr float AccuracyFactor(const State& s, const Config& c) { return detail::At(c.accuracyByLevel, ClampI(s.level, 0, 5)); }

	constexpr bool SwatDue(const State& s, const Config& c, float now) { return s.level >= 4 && now - s.level4Since >= c.swatDelay; }

	inline float SeeRange(const State& s, const Config& c, bool car, const Player& p)
	{
		float r = s.disguised ? c.disguisedRange : (car ? c.seeRangeCar : c.seeRangeFoot);
		if (s.searching && p.exists && p.InBackAlley()) { r *= car ? 0.5f : 0.6f; }
		return r;
	}

	constexpr float HeliRange(const State& s, const Config& c) { return s.disguised ? c.heliDisguisedRange : c.heliSeeRange; }

	constexpr bool HudSearching(const State& s) { return s.level > 0 && s.searching; }
	constexpr float HudCooldown01(const State& s, const Config& c) { return s.level > 0 ? Clamp01(s.evade / Max(1.f, detail::At(c.clearTime, s.level))) : 0.f; }

	constexpr int LevelCap(const State& s, const Config& c, float now)
	{
		if (s.level >= 5) { return 5; }
		if (s.level > 0 && now - s.levelSince < detail::At(c.dwellByLevel, s.level))
		{

			if (!(s.level == 4 && s.copsDown >= c.copsDownForFive && now - s.level4Since >= c.copsDownDwell)) { return s.level; }
		}
		return s.level + 1;
	}

	constexpr void Raise(State& s, const Config& c, int n, float now, const Player& player)
	{
		n = ClampI(n, 0, 5);
		if (n <= s.level) { return; }
		const bool first = s.level == 0;
		if (n >= 4 && s.level < 4) { s.level4Since = now; }
		s.levelSince = now;
		s.level = n;
		s.points = Max(s.points, detail::At(c.thresholds, n - 1));
		s.graceUntil = now + c.responseGrace; s.dispatchTimer = Min(s.dispatchTimer, first ? 1.2f : 0.6f);
		if (first)
		{
			s.arrived = false; s.searching = false; s.evade = 0.f; s.comply = 0.f; s.fleeTimer = 0.f;
			if (player.exists && SqrMagnitude(s.lkp) < 1e-5f * 1e-5f) { s.lkp = player.position; }
		}
		s.events.heatUp++;
	}

	constexpr void Clear(State& s, bool silent = false)
	{
		const bool had = s.level > 0;
		s.level = 0; s.points = 0.f; s.copsSeePlayer = false; s.searching = false; s.evade = 0.f; s.fireAllowed = false; s.fireL1 = false; s.disguised = false; s.arrived = false;
		s.comply = 0.f; s.fleeTimer = 0.f; s.pendingCount = 0; s.copsDown = 0; s.levelSince = -999.f; s.level4Since = -999.f;
		if (had && !silent) { s.events.heatClear++; }
	}

	constexpr void SetLevel(State& s, const Config& c, int n, float now, const Player& player)
	{
		n = ClampI(n, 0, 5);
		if (n == 0) { Clear(s, false); return; }
		if (player.exists) { s.lkp = player.position; }
		if (n < s.level) { s.level = n; s.points = detail::At(c.thresholds, n - 1); return; }
		s.points = Max(s.points, detail::At(c.thresholds, n - 1));
		Raise(s, c, n, now, player);
		s.levelSince = now - 999.f;
		if (n >= 4) { s.level4Since = now - 999.f; }
		if (n >= 2) { s.fireL1 = true; }
	}

	constexpr void Report(State& s, const Config& c, CrimeType type, Vec3 pos, float pts, int minLvl, float now, const Player& player)
	{
		s.points += pts;
		int target = 0;
		for (std::size_t i = 0; i < c.thresholds.size(); i++) { if (s.points >= c.thresholds[i]) { target = static_cast<int>(i) + 1; } }
		target = MaxI(target, minLvl);

		const int cap = LevelCap(s, c, now);
		if (target > cap) { target = cap; if (cap < 5) { s.points = Min(s.points, detail::At(c.thresholds, cap) - 1.f); } }
		if (type == CrimeType::Murder || type == CrimeType::CopAssault || type == CrimeType::CopMurder || type == CrimeType::Explosion) { s.fireL1 = true; }
		if (!s.copsSeePlayer) { s.lkp = pos; }
		s.evade = 0.f;
		if (target > s.level) { Raise(s, c, target, now, player); }
	}

	namespace detail
	{
		constexpr void RemovePending(State& s, int i)
		{
			for (int k = i; k + 1 < s.pendingCount; k++) { s.pending[static_cast<std::size_t>(k)] = s.pending[static_cast<std::size_t>(k + 1)]; }
			s.pendingCount--;
		}
	}

	template <class D>
	void Candidate(State& s, const Config& c, D& d, CrimeType type, Vec3 pos, EntityId victim, float hear, float see, float now, const Player& player)
	{
		if (victim != kNoEntity && victim == s.lastVictim && now - s.lastVictimTime < 1.2f && Points(type) <= Points(s.lastVictimType)) { return; }
		if (victim != kNoEntity) { s.lastVictim = victim; s.lastVictimType = type; s.lastVictimTime = now; }
		const float pts = Points(type); const int minLvl = MinLevel(type);
		if (!s.qaCivilWitness && (d.CopWitness(pos, hear, see, victim) || (s.level > 0 && s.copsSeePlayer))) { Report(s, c, type, pos, pts, minLvl, now, player); return; }

		for (int i = 0; i < s.pendingCount; i++)
		{
			Pending& p = s.pending[static_cast<std::size_t>(i)];
			if (now - p.time < 15.f && SqrMagnitude(p.pos - pos) < 60.f * 60.f)
			{
				p.points += pts * 0.6f; p.minLevel = MaxI(p.minLevel, minLvl);
				if (Points(type) > Points(p.type)) { p.type = type; }
				return;
			}
		}
		const int n = d.CallWitnesses(pos, hear, see, victim, s.nextCrimeId, 2);
		if (n == 0)
		{
			if (type == CrimeType::CarTheft) { s.unnoticedTheft = pos; s.unnoticedTheftTime = now; }
			return;
		}
		if (s.pendingCount >= kMaxPending) { detail::RemovePending(s, 0); }
		Pending& p = s.pending[static_cast<std::size_t>(s.pendingCount++)];
		p.id = s.nextCrimeId++; p.type = type; p.pos = pos; p.points = pts; p.time = now; p.witnesses = n; p.minLevel = minLvl;
	}

	constexpr void WitnessCalled(State& s, const Config& c, int id, float now, const Player& player)
	{
		for (int i = 0; i < s.pendingCount; i++)
		{
			if (s.pending[static_cast<std::size_t>(i)].id != id) { continue; }
			const Pending p = s.pending[static_cast<std::size_t>(i)];
			detail::RemovePending(s, i);
			Report(s, c, p.type, p.pos, p.points, p.minLevel, now, player);
			return;
		}
	}

	constexpr void WitnessLost(State& s, int id)
	{
		for (int i = 0; i < s.pendingCount; i++)
		{
			if (s.pending[static_cast<std::size_t>(i)].id != id) { continue; }
			if (--s.pending[static_cast<std::size_t>(i)].witnesses <= 0) { detail::RemovePending(s, i); }
			return;
		}
	}

	template <class D>
	void OnGunshot(State& s, const Config& c, D& d, Vec3 pos, float radius, float now, const Player& player)
	{
		if (s.level == 1 && s.copsSeePlayer) { s.fireL1 = true; }
		if (now - s.lastGunCrime < 2.5f) { return; }
		s.lastGunCrime = now;
		Candidate(s, c, d, CrimeType::Gunfire, pos, kNoEntity, Max(40.f, radius), 60.f, now, player);
	}

	template <class D>
	void OnExplosion(State& s, const Config& c, D& d, Vec3 pos, float now, const Player& player)
	{
		if (now - s.lastBlastTime < 1.2f && SqrMagnitude(pos - s.lastBlastPos) < 15.f * 15.f) { return; }
		s.lastBlastTime = now; s.lastBlastPos = pos;
		Candidate(s, c, d, CrimeType::Explosion, pos, kNoEntity, 90.f, 90.f, now, player);
	}

	template <class D>
	void OnActorHit(State& s, const Config& c, D& d, EntityId victim, Vec3 victimPos, bool victimIsCop, DamageKind kind, float now, const Player& player)
	{
		if (victim == kNoEntity || kind == DamageKind::Vehicle) { return; }
		if (victimIsCop) { s.fireL1 = true; Report(s, c, CrimeType::CopAssault, victimPos, Points(CrimeType::CopAssault), 2, now, player); }
		else { Candidate(s, c, d, CrimeType::Assault, victimPos, victim, 14.f, 42.f, now, player); }
	}

	template <class D>
	void OnActorKilled(State& s, const Config& c, D& d, EntityId victim, Vec3 victimPos, bool victimIsCop, float now, const Player& player)
	{
		if (victim == kNoEntity) { return; }
		if (victimIsCop) { s.copsDown++; }
		Candidate(s, c, d, victimIsCop ? CrimeType::CopMurder : CrimeType::Murder, victimPos, victim, 16.f, 45.f, now, player);
	}

	template <class D>
	void OnCrime(State& s, const Config& c, D& d, CrimeType t, Vec3 pos, EntityId victim, float now, const Player& player)
	{
		Candidate(s, c, d, t, pos, victim, t == CrimeType::Reckless ? 0.f : 12.f, t == CrimeType::Reckless ? 30.f : 42.f, now, player);
	}

	template <class D>
	void NearMiss(State& s, const Config& c, D& d, Vec3 pos, EntityId who, float now, const Player& player)
	{
		if (now - s.lastReckless < 4.f) { return; }
		s.lastReckless = now;
		OnCrime(s, c, d, CrimeType::Reckless, pos, who, now, player);
	}

	template <class D>
	void DriverEvicted(State& s, const Config& c, D& d, EntityId driver, Vec3 driverPos, float now, const Player& player)
	{
		if (now - s.unnoticedTheftTime > 3.f || SqrMagnitude(s.unnoticedTheft - driverPos) > 25.f * 25.f) { return; }
		s.unnoticedTheftTime = -99.f;
		Candidate(s, c, d, CrimeType::CarTheft, s.unnoticedTheft, driver, 12.f, 42.f, now, player);
	}

	constexpr void OnEnteredVehicle(State& s) { if (s.level > 0 && !s.copsSeePlayer) { s.disguised = true; s.events.disguisedNow = true; } }

	constexpr void OnPlayerDied(State& s) { if (s.level > 0 || s.points > 0.f) { Clear(s, true); } }

	constexpr void GunPointedAt(State& s, const Config& c, float now, const Player& player)
	{
		if (s.level > 0 || !player.exists) { return; }
		s.lkp = player.position; s.fireL1 = true;
		s.points = Max(s.points, c.thresholds[1]);
		Raise(s, c, 2, now, player);
	}

	constexpr void CopProvoked(State& s, const Config& c, float now, const Player& player)
	{
		if (s.level > 0 || !player.exists) { return; }
		s.lkp = player.position;
		s.points = Max(s.points, c.thresholds[0]);
		Raise(s, c, 1, now, player);
	}

	struct SightInput { bool seenByCop = false; float nearestSeeingCop = 999.f; EntityId nearestCopId = kNoEntity; bool seenByCar = false, seenByHeli = false, unitNearLkp = false; };

	inline void Sight(State& s, const Config& c, const SightInput& in, float dt, float now, const Player& player)
	{
		const bool seen = in.seenByCop || in.seenByCar || (s.level >= 3 && in.seenByHeli);
		s.nearestCop = in.nearestSeeingCop;
		if (in.nearestCopId != kNoEntity) { s.nearestCopRef = in.nearestCopId; }
		if (in.unitNearLkp) { s.arrived = true; }
		if (s.level <= 0) { s.copsSeePlayer = false; return; }
		if (seen)
		{
			s.copsSeePlayer = true; s.arrived = true; s.searching = false; s.evade = 0.f;
			s.lkp = player.position; s.lkVel = player.velocity;
			if (s.disguised && s.nearestCop < 12.f) { s.disguised = false; }
		}
		else
		{
			s.copsSeePlayer = false;
			if (s.arrived || now > s.graceUntil)
			{
				float rate = 1.f;
				if (s.disguised) { rate *= 1.5f; }
				if (player.InBackAlley()) { rate *= 1.4f; }
				s.evade += dt * rate;
			}
			if (s.evade > 2.f) { s.searching = true; }
			if (s.evade >= detail::At(c.clearTime, s.level)) { Clear(s, false); }
		}
	}

	inline void Rules(State& s, const Config& c, float dt, float now, const Player& player)
	{
		const float speed = Length(player.velocity);
		if (s.level == 1 && s.copsSeePlayer)
		{
			if (player.armed && (player.aiming || s.nearestCop < 22.f)) { s.fireL1 = true; Raise(s, c, 2, now, player); }
			if (s.level != 1) { s.bustT = 0.f; }
			else if (c.arrestAtOne)
			{

				const bool caught = player.inVehicle ? (speed < 1.5f && s.nearestCop < c.bustReach + 1.1f) : (speed < 2.4f && s.nearestCop < c.bustReach);
				s.bustT = (caught && !s.qaHoldArrest) ? s.bustT + dt : 0.f;
				if (s.bustT >= c.bustHold)
				{
					if (!s.busting) { s.busting = true; s.bustT = 0.f; s.bustStage = 0; s.bustWait = 0.f; s.events.bustStarted = true; }
					return;
				}
			}
			else
			{
				const bool passive = !player.inVehicle && speed < 0.9f && s.nearestCop < 10.5f && !player.armed;
				s.comply = passive ? s.comply + dt : Max(0.f, s.comply - dt * 2.f);
				if (c.complianceClears && s.comply > 4.5f) { s.events.letOff = true; Clear(s, false); return; }
			}
			const bool running = speed > 4.2f || (player.inVehicle && speed > 3.f);
			s.fleeTimer = running ? s.fleeTimer + dt : Max(0.f, s.fleeTimer - dt);
			if (s.fleeTimer > 5.f) { s.points += 20.f; Raise(s, c, 2, now, player); }
		}
		s.fireAllowed = s.level >= 2 || s.fireL1;

		if (s.level >= 2 && speed > 8.f && now - s.lastSpectacle > 3.f) { s.lastSpectacle = now; s.events.spectacle = true; }
	}

	inline constexpr float kBustShow = 1.7f, kBustFadeOut = 0.5f, kBustDark = 0.75f, kBustHoldDark = 0.6f, kBustFadeIn = 0.7f;
	inline constexpr float kBustNotice = 4.5f, kReleaseNotice = 6.f, kBustReleaseYaw = 270.f;
	struct BustEvents
	{
		bool begin = false;
		bool fadeOut = false;
		bool release = false;
		bool fadeIn = false;
		int fine = 0;
	};

	constexpr BustEvents BustStep(State& s, const Config& c, float dt, int money)
	{
		BustEvents e{};
		if (!s.busting) { return e; }
		if (s.bustStage == 0) { e.begin = true; s.bustStage = 1; s.bustWait = 0.f; }
		for (;;)
		{

			const float seconds = s.bustStage == 1 ? kBustShow : (s.bustStage == 2 ? kBustDark : kBustHoldDark);
			if (s.bustWait < seconds) { s.bustWait += dt; return e; }
			s.bustWait = 0.f;
			if (s.bustStage == 1) { e.fadeOut = true; s.bustStage = 2; }
			else if (s.bustStage == 2)
			{
				e.release = true;
				e.fine = ClampI(s.rng.Next(c.bustFineMin, c.bustFineMax + 1), 0, MaxI(0, money));
				Clear(s, true);
				s.bustStage = 3;
			}
			else { e.fadeIn = true; s.busting = false; s.bustStage = 0; return e; }
		}
	}

	inline constexpr std::array<float, 7> kReleaseOffsetsX = { 0.f, 1.6f, 2.4f, 3.2f, -1.6f, -2.4f, 4.2f };

	struct Units
	{
		int footAlive = 0;
		int swatAlive = 0;
		int longGunsAlive = 0;
		int copsEver = 0;
		int cars = 0;
		bool heli = false;
		bool canSpawnCar = false, canSpawnHeli = false;
	};

	struct NewOfficer { bool swat = false; WeaponClass gun = WeaponClass::Pistol; };

	template <class Roll>
	constexpr NewOfficer NextOfficer(const State& s, const Config& c, int swatAlive, int longGunsAlive, int copsEver, bool preferSwat, float now, Roll&& roll01)
	{
		const int lvl = ClampI(s.level, 0, 5);
		if ((preferSwat || lvl >= 4) && SwatDue(s, c, now) && swatAlive < MaxI(detail::At(c.swatByLevel, lvl), preferSwat ? c.swatSquad : 0))
		{
			const int k = copsEver % 4;
			return { true, k == 3 ? WeaponClass::Shotgun : (k == 1 ? WeaponClass::SMG : WeaponClass::Rifle) };
		}
		WeaponClass g = WeaponClass::Pistol;
		if (longGunsAlive < detail::At(c.longGunsByLevel, lvl)) { g = roll01() < 0.65 ? WeaponClass::Rifle : WeaponClass::Shotgun; }
		return { false, g };
	}

	constexpr int CrewRoom(const State& s, const Config& c, int footAlive, bool swatVan, int wanted)
	{
		if (s.level <= 0) { return 0; }
		return MinI(wanted, MaxI(0, detail::At(c.footByLevel, s.level) + (swatVan ? 6 : 2) - footAlive));
	}
	constexpr float DispatchGap(const State& s, const Config& c) { return c.dispatchGap * (s.level >= 5 ? 0.5f : (s.level == 4 ? 0.75f : 1.f)); }

	template <class D>
	void Dispatch(State& s, const Config& c, D& d, float dt, float now, const Player& player)
	{
		s.dispatchTimer -= dt;
		if (s.dispatchTimer > 0.f) { return; }
		const Units u = d.Count();
		const int foot = u.footAlive, cars = u.cars;
		const int wantFoot = detail::At(c.footByLevel, s.level), wantCars = detail::At(c.carsByLevel, s.level);
		const float gap = DispatchGap(s, c);

		if (s.level >= 3 && !u.heli && u.canSpawnHeli && now >= s.heliRetry)
		{
			s.heliRetry = now + 45.f;
			d.SpawnHeli();
		}

		if (s.level >= 4 && player.inVehicle && Length(player.velocity) > 8.f && now - s.lastRoadblock > 18.f && u.canSpawnCar)
		{
			if (d.Roadblock()) { s.lastRoadblock = now; s.dispatchTimer = gap; return; }
			s.lastRoadblock = now - 13.f;
		}
		if (cars < wantCars && u.canSpawnCar && d.DispatchCar()) { s.dispatchTimer = gap; return; }
		const bool carsDeliver = u.canSpawnCar && wantCars > 0 && cars > 0;
		const int floorFoot = carsDeliver ? MinI(2, wantFoot) : wantFoot;
		const int swatShort = SwatDue(s, c, now) ? detail::At(c.swatByLevel, s.level) - u.swatAlive : 0;
		if (swatShort > 0 && foot < wantFoot + 3 && (now - s.lastCrewTime > 10.f || foot < floorFoot))
		{

			if (d.DispatchFoot(MinI(c.swatSquad, swatShort))) { s.dispatchTimer = gap; s.lastCrewTime = now; return; }
		}
		else if (foot < floorFoot || (foot < wantFoot && now - s.lastCrewTime > 14.f))
		{
			if (d.DispatchFoot(MinI(2, wantFoot - foot))) { s.dispatchTimer = gap; s.lastCrewTime = now; return; }
		}
		s.dispatchTimer = 0.6f;
	}

	template <class D>
	void Step(State& s, const Config& c, D& d, float dt, float now, const Player& player)
	{
		if (!player.exists) { return; }
		if (player.dead) { if (!s.deadHandled) { s.deadHandled = true; OnPlayerDied(s); } return; }
		s.deadHandled = false;
		if (s.busting) { return; }
		if (s.level == 0 && s.points > 0.f) { s.points = Max(0.f, s.points - 1.5f * dt); }
		s.tick -= dt;
		if (s.tick <= 0.f)
		{
			const float step = 0.2f - s.tick; s.tick = 0.2f;
			const SightInput in = d.Look();
			Sight(s, c, in, step, now, player);
			if (s.level > 0) { Rules(s, c, step, now, player); Dispatch(s, c, d, step, now, player); }
		}
	}

	struct CopInfo
	{
		EntityId id = kNoEntity;
		Vec3 position{}, eye{};
		bool alive = false, down = false;
		bool seesPlayer = false;
		bool leaving = false;
		bool swat = false; WeaponClass gun = WeaponClass::Pistol;
	};

	template <class W>
	struct Scene
	{
		State& s; const Config& c; W& w; const Player& player; float now;

		constexpr bool HasCar(EntityId car) const { for (int i = 0; i < s.policeCarCount; i++) { if (detail::At(s.policeCars, i) == car) { return true; } } return false; }
		constexpr void AddCar(EntityId car) { if (s.policeCarCount < kMaxPoliceCars) { s.policeCars[static_cast<std::size_t>(s.policeCarCount++)] = car; } }
		constexpr void RemoveCarAt(int i)
		{
			for (int k = i; k + 1 < s.policeCarCount; k++) { s.policeCars[static_cast<std::size_t>(k)] = s.policeCars[static_cast<std::size_t>(k + 1)]; }
			s.policeCarCount--;
		}

		int FootAlive() { int n = 0; for (int i = 0, k = w.CopCount(); i < k; i++) { const CopInfo ci = w.Cop(i); if (ci.alive && !ci.leaving) { n++; } } return n; }
		int SwatAlive() { int n = 0; for (int i = 0, k = w.CopCount(); i < k; i++) { const CopInfo ci = w.Cop(i); if (ci.alive && ci.swat) { n++; } } return n; }
		int LongGunsAlive() { int n = 0; for (int i = 0, k = w.CopCount(); i < k; i++) { const CopInfo ci = w.Cop(i); if (ci.alive && !ci.swat && ci.gun != WeaponClass::Pistol) { n++; } } return n; }
		Units Count()
		{
			Units u{};
			u.footAlive = FootAlive(); u.swatAlive = SwatAlive(); u.longGunsAlive = LongGunsAlive(); u.copsEver = w.CopCount();
			u.cars = s.policeCarCount; u.heli = s.heli != kNoEntity; u.canSpawnCar = w.CanSpawnCar(); u.canSpawnHeli = w.CanSpawnHeli();
			return u;
		}

		bool CopWitness(Vec3 pos, float hear, float see, EntityId victim)
		{
			const Vec3 at = pos + Vec3{ 0.f, 1.2f, 0.f };
			for (int i = 0, k = w.CopCount(); i < k; i++)
			{
				const CopInfo ci = w.Cop(i);
				if (!ci.alive || ci.down || (victim != kNoEntity && ci.id == victim)) { continue; }
				const float dist = Distance(ci.position, pos);
				if (dist <= hear || (dist <= see && !w.Blocked(ci.eye, at))) { return true; }
			}
			for (int i = 0; i < s.policeCarCount; i++)
			{
				const EntityId car = detail::At(s.policeCars, i);
				if (!w.CarExists(car)) { continue; }
				const Vec3 cp = w.CarPosition(car) + Vec3{ 0.f, 1.7f, 0.f };
				if (SqrMagnitude(cp - pos) < 45.f * 45.f && !w.Blocked(cp, at)) { return true; }
			}

			for (int i = 0, k = w.PatrolUnitCount(); i < k; i++)
			{
				const EntityId car = w.PatrolUnit(i);
				if (car == kNoEntity || !w.CarActive(car)) { continue; }
				const Vec3 cp = w.CarPosition(car) + Vec3{ 0.f, 1.7f, 0.f };
				if (SqrMagnitude(cp - pos) < 45.f * 45.f && !w.Blocked(cp, at)) { return true; }
			}
			return false;
		}
		int CallWitnesses(Vec3 pos, float hear, float see, EntityId victim, int crimeId, int max) { return w.FindWitnesses(pos, hear, see, victim, crimeId, max); }

		SightInput Look()
		{
			SightInput in{};
			bool seen = false, near = false;
			const Vec3 pc = player.Chest();
			for (int i = 0, k = w.CopCount(); i < k; i++)
			{
				const CopInfo ci = w.Cop(i);
				if (!ci.alive || ci.down) { continue; }
				const float dist = Distance(ci.position, player.position);
				if (ci.seesPlayer) { seen = true; in.seenByCop = true; if (dist < in.nearestSeeingCop) { in.nearestSeeingCop = dist; in.nearestCopId = ci.id; } }
				if (SqrMagnitude(ci.position - s.lkp) < 45.f * 45.f) { near = true; }
			}
			if (s.level > 0)
			{

				for (int i = 0, k = w.PatrolUnitCount(); i < k; i++)
				{
					const EntityId car = w.PatrolUnit(i);
					if (car == kNoEntity || !w.CarActive(car) || HasCar(car) || SqrMagnitude(w.CarPosition(car) - pc) > 220.f * 220.f) { continue; }
					AddCar(car);
				}
			}
			const float carRange = SeeRange(s, c, true, player);
			for (int i = s.policeCarCount - 1; i >= 0; i--)
			{
				const EntityId car = detail::At(s.policeCars, i);
				if (!w.CarActive(car)) { RemoveCarAt(i); continue; }
				const Vec3 cp = w.CarPosition(car) + Vec3{ 0.f, 1.7f, 0.f };
				const float d2 = SqrMagnitude(cp - pc);
				if (d2 > 260.f * 260.f) { RemoveCarAt(i); continue; }
				if (SqrMagnitude(cp - s.lkp) < 50.f * 50.f) { near = true; }
				if (!seen && d2 < carRange * carRange && !w.Blocked(cp, pc)) { seen = true; in.seenByCar = true; }
			}
			if (s.level >= 3 && !seen && w.HeliBeamOnPlayer()) { seen = true; in.seenByHeli = true; }
			if (s.heli != kNoEntity)
			{
				if (!w.HeliActive(s.heli)) { s.heli = kNoEntity; }
				else if (s.level >= 3 && !w.HeliHasBeam())
				{
					const Vec3 hp = w.HeliPosition(s.heli); Vec3 flat = hp - pc; flat.y = 0.f;
					const float r = HeliRange(s, c);
					if (SqrMagnitude(flat) < 130.f * 130.f) { near = true; }
					if (!seen && SqrMagnitude(flat) < r * r && !w.Blocked(hp, pc)) { seen = true; in.seenByHeli = true; }
				}
			}
			in.unitNearLkp = near;
			return in;
		}

		EntityId SpawnForLevel(Vec3 pos, float yaw, bool preferSwat)
		{
			const int lvl = ClampI(s.level, 0, 5);

			if ((preferSwat || lvl >= 4) && SwatDue(s, c, now) && SwatAlive() < MaxI(detail::At(c.swatByLevel, lvl), preferSwat ? c.swatSquad : 0))
			{
				const int k = w.CopCount() % 4;
				return w.SpawnCop(pos, yaw, true, k == 3 ? WeaponClass::Shotgun : (k == 1 ? WeaponClass::SMG : WeaponClass::Rifle));
			}
			WeaponClass g = WeaponClass::Pistol;
			if (LongGunsAlive() < detail::At(c.longGunsByLevel, lvl)) { g = s.rng.NextDouble() < 0.65 ? WeaponClass::Rifle : WeaponClass::Shotgun; }
			return w.SpawnCop(pos, yaw, false, g);
		}

		void SpawnCrew(EntityId car, Vec3 doorPos, int count)
		{
			const bool hasCar = car != kNoEntity;
			if (hasCar && !HasCar(car)) { AddCar(car); }
			if (s.level <= 0) { return; }
			const bool van = hasCar && w.IsSwatVan(car);
			count = CrewRoom(s, c, FootAlive(), van, count);
			Vec3 to = (player.exists ? player.position : s.lkp) - doorPos; to.y = 0.f;
			const float yaw = Atan2(to.x, to.z) * kRad2Deg;
			const Vec3 carPos = hasCar ? w.CarPosition(car) : Vec3{}, side = hasCar ? w.CarRight(car) : kRight, fwd = hasCar ? w.CarForward(car) : kForward;
			int made = 0;
			for (int i = 0; i < count; i++)
			{
				Vec3 p = doorPos;
				if (i == 1) { p = hasCar ? carPos - side * Dot(doorPos - carPos, side) : doorPos + side * 1.4f; }
				else if (i >= 2) { p = hasCar ? carPos - fwd * (3.6f + 0.9f * static_cast<float>(i / 2 - 1)) + side * (i % 2 == 0 ? 0.8f : -0.8f) : doorPos + side * 1.4f * static_cast<float>(i); }
				const EntityId cop = SpawnForLevel(p, yaw, van);
				if (cop == kNoEntity) { continue; }
				w.SetCopCrewCar(cop, car);
				w.SetCopFlanker(cop, (i == 1 || i == 3) && count > 1 && s.rng.NextDouble() < 0.5);
				made++;
			}
			if (made > 0) { s.lastCrewTime = now; s.arrived = true; }
		}

		bool SpawnHeli()
		{
			Vec3 back = -w.ViewDir(); back.y = 0.f;
			if (SqrMagnitude(back) < 0.01f) { back = kForward; }
			s.heli = w.SpawnPoliceHeli(player.position + Normalized(back) * 240.f + kUp * 70.f);
			return s.heli != kNoEntity;
		}

		bool Roadblock()
		{
			if (!w.CanSpawnCar() || !player.exists) { return false; }
			const Vec3 pp = player.position; Vec3 pv = player.velocity; pv.y = 0.f;
			if (SqrMagnitude(pv) < 1.f) { pv = player.forward; }

			const float wantD = Clamp(60.f + Length(pv) * 4.5f, 90.f, 170.f);
			pv.y = 0.f; pv = Normalized(pv);
			float best = -1e9f; Vec3 pos{}, dir = kForward; bool found = false;
			for (const map::Lane& l : map::Lanes())
			{
				const float len = Distance(l.a, l.b); const int steps = MaxI(1, CeilToInt(len / 30.f));
				for (int k = 0; k < steps; k++)
				{
					const Vec3 p = LerpV(l.a, l.b, (static_cast<float>(k) + 0.5f) / static_cast<float>(steps));
					const Vec3 to = p - pp; const float dist = Length(to);
					if (dist < 65.f || dist > 195.f) { continue; }
					const float ahead = Dot(pv, to / dist);
					if (ahead < 0.8f) { continue; }
					if (w.Visible(p)) { continue; }
					float score = ahead * 10.f - Abs(dist - wantD) * 0.05f;

					Vec3 ld = l.Dir(); ld.y = 0.f;
					const float side = Abs(to.x * pv.z - to.z * pv.x);
					if (Abs(Dot(Normalized(ld), pv)) > 0.92f && side < 9.f) { score += 6.f; }
					if (score > best) { best = score; pos = p; dir = l.Dir(); found = true; }
				}
			}
			if (!found) { return false; }
			const Vec3 right{ dir.z, 0.f, -dir.x };
			const EntityId car = w.SpawnPoliceCar(pos - right * 0.8f, YawRotation(78.f) * dir);
			if (car == kNoEntity) { return false; }
			AddCar(car); s.roadblockUnit = car;
			w.CarHold(car, 25.f);
			SpawnCrew(car, pos + dir * 3.2f + right * 1.5f, 2);
			return true;
		}

		bool DispatchCar()
		{
			const Vec3 pp = player.position; Vec3 pv = player.velocity; pv.y = 0.f;
			float best = -1e9f; Vec3 bestPos{}, bestDir = kForward; bool found = false;
			for (const map::Lane& l : map::Lanes())
			{
				for (int k = 0; k < 2; k++)
				{
					const Vec3 p = k == 0 ? l.a + l.Dir() * 3.f : LerpV(l.a, l.b, 0.5f);
					const float dist = Distance(p, pp);
					if (dist < 55.f || dist > 190.f) { continue; }
					if (w.Visible(p)) { continue; }
					if (w.TrafficNear(p, 7.f)) { continue; }
					float score = -Abs(dist - 90.f) * 0.1f + static_cast<float>(s.rng.NextDouble()) * 4.f;
					if (l.entry && k == 0) { score += 1.5f; }
					if (Dot(l.Dir(), Normalized(pp - p)) > 0.2f) { score += 3.f; }
					if (SqrMagnitude(pv) > 16.f && Dot(Normalized(pv), Normalized(p - pp)) > 0.5f) { score += 3.f; }
					if (score > best) { best = score; bestPos = p; bestDir = l.Dir(); found = true; }
				}
			}
			if (!found) { return false; }
			const EntityId car = w.SpawnPoliceCar(bestPos, bestDir);
			if (car == kNoEntity) { return false; }
			AddCar(car);
			return true;
		}

		bool HiddenPoint(Vec3 around, float rMin, float rMax, Vec3& p)
		{
			p = around;
			Vec3 fallback{}; bool haveFallback = false;
			for (int t = 0; t < 14; t++)
			{
				const float a = static_cast<float>(s.rng.NextDouble()) * kPi * 2.f;
				const float r = Lerp(rMin, rMax, static_cast<float>(s.rng.NextDouble()));
				const Vec3 cnd = around + Vec3{ Cos(a) * r, 0.f, Sin(a) * r };
				Vec3 nav{};
				if (!w.NavSampleXZ(cnd.x, cnd.z, 3.f, nav)) { continue; }
				Vec3 pn{};
				const Vec3 target = w.NavSample(player.position, 4.f, pn) ? pn : player.position;
				if (w.PathLength(nav, target) < 0.f) { continue; }
				if (!w.Visible(nav)) { p = nav; return true; }
				if (!haveFallback || Distance(nav, player.position) > Distance(fallback, player.position)) { fallback = nav; haveFallback = true; }
			}
			if (haveFallback) { p = fallback; return true; }
			return false;
		}

		bool DispatchFoot(int n)
		{
			Vec3 p{};
			if (!HiddenPoint(player.position, 32.f, 62.f, p)) { return false; }
			Vec3 to = s.lkp - p; to.y = 0.f;
			const float yaw = Atan2(to.x, to.z) * kRad2Deg;
			int made = 0;
			for (int i = 0; i < n; i++)
			{
				const Vec3 off{ static_cast<float>(i % 2) * 1.3f - 0.6f, 0.f, static_cast<float>(-(i / 2)) * 1.4f };
				const EntityId cop = SpawnForLevel(p + YawRotation(yaw) * off, yaw, false);
				if (cop != kNoEntity) { w.SetCopFlanker(cop, (w.CopCount() % 3) == 0); made++; }
			}
			return made > 0;
		}

		Vec3 SearchPoint(Vec3 from, int n)
		{
			const Vec3 guess = s.lkp + ClampMagnitude(s.lkVel, 8.f) * Min(s.evade, 4.f) * 0.6f;
			const float r = 6.f + 5.f * static_cast<float>(MinI(n, 5));
			for (int t = 0; t < 6; t++)
			{
				const float a = static_cast<float>(s.rng.NextDouble()) * kPi * 2.f;
				const Vec3 cnd = guess + Vec3{ Cos(a), 0.f, Sin(a) } * r * (0.5f + static_cast<float>(s.rng.NextDouble()));
				Vec3 nav{};
				if (w.NavSampleXZ(cnd.x, cnd.z, 3.f, nav) && w.PathLength(from, nav) > 0.f) { return nav; }
			}
			return s.lkp;
		}

		Vec3 ReleasePoint()
		{
			const Vec3 st = map::PoliceStation;
			for (const float dx : kReleaseOffsetsX)
			{
				Vec3 nav{};
				if (w.NavSampleXZ(st.x + dx, st.z, 1.f, nav) && !w.IsCarriageway(nav)) { return nav; }
			}
			return st;
		}
	};

	template <class W>
	void Update(State& s, const Config& c, W& w, float dt, float now, const Player& player)
	{
		Scene<W> scene{ s, c, w, player, now };
		Step(s, c, scene, dt, now, player);
	}
}

#pragma once

#include "ph/Contracts.h"
#include "ph/Core.h"

#include <array>

namespace ph::ped
{
	enum class State : std::uint8_t { Idle, Walk, WaitKerb, Cross, UseSpot, Follow, Watch, Flee, Cower, HandsUp, Fight, Stagger, Phone, Job, Queue, Play, Chat };
	constexpr bool Panicking(State s) { return s == State::Flee || s == State::Cower || s == State::HandsUp; }
	constexpr bool Placed(State s) { return s == State::UseSpot || s == State::Job || s == State::Queue || s == State::Play; }
	inline constexpr float kEyeHeight = 1.62f, kChestHeight = 1.22f;

	struct Traits
	{
		float walkSpeed = 1.4f, runSpeed = 5.f;
		float courage = 0.3f;
		float curiosity = 0.4f;
		float lawful = 0.6f;
		float alert = 1.f;
		float friendly = 0.5f;
		int cash = 0;
	};
	inline constexpr int kRobberyCashMin = 20, kRobberyCashMax = 140;
	inline constexpr int kTargetPeds = 48;

	template <class Rng>
	Traits RollTraits(Rng& rng, float modelPace = 0.f)
	{
		Traits t;
		const float u = static_cast<float>(rng.NextDouble());
		t.walkSpeed = modelPace > 0.f ? modelPace : 1.2f + 0.4f * static_cast<float>(rng.NextDouble());
		t.runSpeed = 4.4f + 1.3f * static_cast<float>(rng.NextDouble());
		t.courage = u < 0.08f ? 0.86f + 0.14f * static_cast<float>(rng.NextDouble()) : 0.05f + 0.65f * static_cast<float>(rng.NextDouble());
		t.curiosity = static_cast<float>(rng.NextDouble());
		t.lawful = static_cast<float>(rng.NextDouble());
		t.alert = 0.65f + 0.6f * static_cast<float>(rng.NextDouble());
		t.friendly = static_cast<float>(rng.NextDouble());
		t.cash = rng.Next(kRobberyCashMin, kRobberyCashMax + 1);
		return t;
	}

	template <class Rng>
	Traits CopTraits(Rng& rng, bool swat)
	{
		Traits t; t.walkSpeed = 1.6f; t.runSpeed = (swat ? 5.5f : 5.3f) + static_cast<float>(rng.NextDouble()) * 0.4f; t.courage = 1.f; t.curiosity = 0.f; t.lawful = 1.f; t.alert = 1.2f;
		return t;
	}

	template <class Rng> float Rnd(Rng& rng, float a, float b) { return a + static_cast<float>(rng.NextDouble()) * (b - a); }
	template <class Rng> bool Chance(Rng& rng, float p) { return rng.NextDouble() < static_cast<double>(p); }

	enum class ThreatKind : std::uint8_t { Shot = 0, Blast = 1, Violence = 2 };
	struct Threat { Vec3 pos{}; float radius = 0.f, time = 0.f; EntityId source = kNoEntity; ThreatKind kind = ThreatKind::Shot; };

	constexpr float ShotThreatRadius(float eventRadius) { return eventRadius <= 0.f ? 60.f : eventRadius; }
	constexpr float BlastThreatRadius(float eventRadius) { return Max(70.f, eventRadius * 6.f); }
	inline constexpr float kKilledThreatRadius = 24.f, kHurtThreatRadius = 18.f;

	constexpr bool HurtIsThreat(DamageKind kind, float amount) { return !(kind == DamageKind::Fall || kind == DamageKind::Drown) && !(kind == DamageKind::Vehicle && amount < 10.f); }

	struct ThreatLog
	{
		std::array<Threat, 32> ring{}; int seq = 0; float lastShot = 0.f;
		constexpr const Threat& Get(int s) const { return ring[static_cast<std::size_t>(s & 31)]; }

		constexpr bool Add(Vec3 pos, float radius, EntityId source, ThreatKind kind, float now)
		{
			if (kind == ThreatKind::Shot && now - lastShot < 0.25f) { const Threat& last = Get(seq); if (last.kind == ThreatKind::Shot && SqrMagnitude(last.pos - pos) < 9.f) { return false; } }
			if (kind == ThreatKind::Shot) { lastShot = now; }
			seq++;
			ring[static_cast<std::size_t>(seq & 31)] = { pos, radius, now, source, kind };
			return true;
		}
	};

	constexpr bool Senses(const Threat& t, float dist, bool clearLine)
	{
		if (t.kind == ThreatKind::Shot) { return dist <= t.radius * 0.9f; }
		if (t.kind == ThreatKind::Blast) { return dist <= t.radius; }
		return dist <= t.radius && (dist < 8.f || clearLine);
	}
	inline constexpr float kThreatMaxAge = 3.f; inline constexpr int kThreatBacklog = 30;

	inline constexpr float kSpectacleGap = 1.5f, kSpectacleMaxAge = 2.f, kSpectacleNear = 9.f, kSpectacleFar = 46.f, kSpectacleCuriosity = 0.45f;
	constexpr bool CrimeIsSpectacle(CrimeType t) { return t == CrimeType::Reckless || t == CrimeType::CarTheft || t == CrimeType::HitAndRun; }
	constexpr bool WatchesSpectacle(State s, const Traits& tr, bool jogger, float dist, float age, bool clearLine)
	{
		return age < kSpectacleMaxAge && dist > kSpectacleNear && dist < kSpectacleFar && tr.curiosity > kSpectacleCuriosity && (s == State::Walk || s == State::Idle || s == State::Follow) && !jogger && clearLine;
	}

	struct Mind
	{
		State state = State::Idle; float stateTime = 0.f, stateUntil = 0.f; State resume = State::Idle;
		bool nervous = false;
		Vec3 threatPos{}; float threatTime = -99.f, lastFleePlan = -99.f, aimedUntil = 0.f, nextAimCheck = 0.f;
		bool robbed = false; float robAt = 0.f;
		int crimeId = -1; float callTimer = 0.f;
		float lastTaunt = -99.f; int taunts = 0;
		float evictedUntil = 0.f; bool fightsBack = false;
		float bumpUntil = 0.f, fightNext = 0.f, fightGiveUp = 0.f, punchAt = 0.f;
		float thinkInterval = 0.2f;
		constexpr bool IsWitness() const { return crimeId >= 0; }
	};

	enum class Reaction : std::uint8_t { None, Watch, Look, Cower, Flee };
	struct ThreatReaction
	{
		Reaction what = Reaction::None;
		float seconds = 0.f;
		bool scream = false;
		bool abortCall = false;
	};

	template <class Rng>
	ThreatReaction ReactToThreat(Mind& m, const Traits& tr, ThreatKind kind, Vec3 pos, float dist, float now, Rng& rng)
	{
		ThreatReaction r;
		if (m.state == State::Fight && kind == ThreatKind::Violence && now - m.threatTime < 2.f) { return r; }
		const bool calm = !Panicking(m.state);
		if (kind == ThreatKind::Shot && dist > 40.f && calm)
		{
			if (tr.curiosity > 0.6f && tr.courage > 0.3f && !Placed(m.state)) { r.what = Reaction::Watch; r.seconds = Rnd(rng, 3.f, 7.f); return r; }
			if (dist > 55.f) { r.what = Reaction::Look; r.seconds = 2.f; return r; }
		}
		if (kind == ThreatKind::Violence && dist > 14.f && calm && tr.curiosity > 0.78f && tr.courage > 0.5f && !Placed(m.state)) { r.what = Reaction::Watch; r.seconds = Rnd(rng, 3.f, 6.f); return r; }
		m.threatPos = pos; m.threatTime = now;
		if (m.state == State::Phone && dist < 16.f) { r.abortCall = true; }
		if (dist < 9.f && tr.courage < 0.3f && calm && Chance(rng, 0.5f)) { r.what = Reaction::Cower; return r; }
		r.what = Reaction::Flee; r.scream = dist < 28.f;
		return r;
	}

	struct CowerStart { bool endUseFirst = false; bool scream = false; };

	template <class Rng>
	CowerStart StartCower(Mind& m, bool busy, Rng& rng)
	{
		CowerStart c;
		if (busy) { c.endUseFirst = true; return c; }
		m.state = State::Cower; m.stateTime = 0.f; m.stateUntil = Rnd(rng, 4.f, 7.f);
		c.scream = Chance(rng, 0.6f);
		return c;
	}

	constexpr bool CowerOver(const Mind& m, float now) { return m.state == State::Cower && now - m.threatTime > m.stateUntil; }

	struct FleePlan
	{
		bool skip = false;
		bool endUseFirst = false;
		bool scream = false, sayPanic = false;
		float distance = 0.f;
	};

	template <class Rng>
	FleePlan FleeBegin(Mind& m, float now, bool scream, bool force, bool busy, Rng& rng)
	{
		FleePlan p;
		if (m.state == State::Flee && !force && now - m.lastFleePlan < 1.5f) { p.skip = true; return p; }
		if (busy) { p.endUseFirst = true; return p; }
		m.nervous = true; m.thinkInterval = 0.2f;
		if (m.state != State::Flee) { if (scream && Chance(rng, 0.5f)) { p.scream = true; } else if (Chance(rng, 0.25f)) { p.sayPanic = true; } }
		p.distance = Rnd(rng, 28.f, 46.f);
		return p;
	}

	template <class Rng>
	bool FleeResult(Mind& m, float now, bool wayFound, Rng& rng)
	{
		if (wayFound) { m.state = State::Flee; m.stateTime = 0.f; m.lastFleePlan = now; return false; }
		if (m.state != State::Cower) { m.state = State::Cower; m.stateTime = 0.f; m.stateUntil = Rnd(rng, 4.f, 7.f); return true; }
		return false;
	}
	enum class FleeNext : std::uint8_t { KeepRunning, Phone, RunAgain, Idle };

	template <class Rng>
	FleeNext ThinkFlee(Mind& m, float distToThreat, bool arrived, bool pathBadOrStuck, float now, Rng& rng)
	{
		if (m.IsWitness() && (distToThreat > 22.f || arrived) && now - m.threatTime > 0.8f) { return FleeNext::Phone; }
		if (arrived || pathBadOrStuck)
		{
			if (now - m.threatTime < 6.f) { return FleeNext::RunAgain; }
			m.state = State::Idle; m.stateUntil = now + Rnd(rng, 0.5f, 2.f);
			return FleeNext::Idle;
		}
		return FleeNext::KeepRunning;
	}

	inline constexpr float kAimCheckEvery = 0.4f, kAimHold = 1.6f, kAimRange = 28.f;

	constexpr bool AimedAt(float dist, float angleDeg, bool clearLine) { return !(dist > kAimRange || dist < 0.3f) && !(angleDeg > Lerp(10.f, 4.5f, dist / kAimRange)) && clearLine; }
	enum class AimReaction : std::uint8_t { None, HandsUp, Fight, Flee };
	struct AimResult { AimReaction what = AimReaction::None; bool sayPanic = false; bool scream = false; };

	template <class Rng>
	AimResult OnAimedAt(Mind& m, const Traits& tr, Vec3 playerPos, float dist, bool busy, float now, Rng& rng)
	{
		AimResult r;
		m.aimedUntil = now + kAimHold;
		if (m.state == State::HandsUp || m.state == State::Cower || m.state == State::Fight) { return r; }
		m.threatPos = playerPos; m.threatTime = now;
		if (dist < 12.f && tr.courage < 0.62f && !busy)
		{
			m.state = State::HandsUp; m.stateTime = 0.f; m.robAt = Rnd(rng, 1.1f, 2.1f);
			r.what = AimReaction::HandsUp; r.sayPanic = Chance(rng, 0.5f);
		}
		else if (tr.courage >= 0.97f && dist < 8.f && !busy) { r.what = AimReaction::Fight; }
		else if (tr.courage < 0.86f) { r.what = AimReaction::Flee; r.scream = dist < 15.f; }
		return r;
	}
	struct HandsUpResult { bool robbed = false; int cash = 0; bool flee = false; };

	constexpr HandsUpResult ThinkHandsUp(Mind& m, Traits& tr, float sqrDistToPlayer, float now)
	{
		HandsUpResult r;
		if (!m.robbed && tr.cash > 0 && m.stateTime > m.robAt && now <= m.aimedUntil && sqrDistToPlayer < 9.f * 9.f) { m.robbed = true; r.robbed = true; r.cash = tr.cash; tr.cash = 0; }
		if (now > m.aimedUntil) { r.flee = true; }
		return r;
	}

	constexpr bool NoticesCrime(bool alive, bool isWitness, bool down, bool recentlyEvicted, bool isVictim, float dist, float hear, float see, bool clearLine)
	{
		if (!alive || isWitness) { return false; }
		if (down && !recentlyEvicted) { return false; }
		return dist <= hear || isVictim || (recentlyEvicted && dist < 25.f) || (dist <= see && clearLine);
	}
	inline constexpr int kWitnessSightChecks = 8;
	constexpr float WitnessRank(bool isVictim, float lawful) { return isVictim ? 2.f : lawful; }
	enum class WitnessStart : std::uint8_t { Lost, Later, Phone, Flee, Nothing };

	constexpr WitnessStart BecomeWitness(Mind& m, int id, Vec3 crimePos, bool alive, bool down, bool busy, float dist, float now)
	{
		if (!alive) { return WitnessStart::Lost; }
		m.crimeId = id; m.threatPos = crimePos; m.threatTime = now;
		if (down) { return WitnessStart::Later; }
		if (dist > 24.f && !busy) { return WitnessStart::Phone; }
		return !Panicking(m.state) ? WitnessStart::Flee : WitnessStart::Nothing;
	}

	template <class Rng>
	void StartPhone(Mind& m, bool qaLongCall, Rng& rng)
	{
		m.state = State::Phone; m.stateTime = 0.f; m.callTimer = Rnd(rng, 4.5f, 7.f);
		if (qaLongCall) { m.callTimer = 12.f; }
	}

	constexpr int ThinkPhone(Mind& m, float dt)
	{
		m.callTimer -= dt;
		if (m.callTimer > 0.f) { return -1; }
		const int id = m.crimeId; m.crimeId = -1;
		return id;
	}

	constexpr int AbortCall(Mind& m) { const int id = m.crimeId; m.crimeId = -1; return id; }

	constexpr bool IdleWitnessPhones(const Mind& m, bool busy) { return m.state == State::Idle && m.IsWitness() && !busy; }

	struct GreetResult { bool ignored = false; bool sells = false; bool replies = false; float replyDelay = 0.f; bool stopsToChat = false; };

	template <class Rng>
	GreetResult Greeted(Mind& m, const Traits& tr, bool aliveAndUp, bool vendorAtCart, bool busy, bool jogger, float now, Rng& rng)
	{
		GreetResult g;
		if (!aliveAndUp || Panicking(m.state) || m.state == State::Fight || m.state == State::Phone || m.state == State::Stagger) { g.ignored = true; return g; }
		if (vendorAtCart) { g.sells = true; return g; }
		const bool warm = tr.friendly > 0.2f && !m.nervous;
		if (warm) { g.replies = true; g.replyDelay = Rnd(rng, 0.6f, 0.95f); }
		if (!warm || Placed(m.state) || busy || m.state == State::WaitKerb || m.state == State::Cross || jogger) { return g; }
		m.state = State::Chat; m.stateTime = 0.f; m.stateUntil = now + Rnd(rng, 2.6f, 4.f);
		g.stopsToChat = true;
		return g;
	}
	enum class TauntReaction : std::uint8_t { Ignored, Fight, Flee, Argue };
	struct TauntResult { TauntReaction what = TauntReaction::Ignored; float replyDelay = 0.f; bool stopsToChat = false; };

	template <class Rng>
	TauntResult Taunted(Mind& m, const Traits& tr, Vec3 playerPos, bool aliveAndUp, bool isGuard, bool playerArmed, bool busy, float now, Rng& rng)
	{
		TauntResult t;
		if (!aliveAndUp || Panicking(m.state) || m.state == State::Fight || m.state == State::Phone) { return t; }
		m.taunts = now - m.lastTaunt < 25.f ? m.taunts + 1 : 1; m.lastTaunt = now;
		m.threatPos = playerPos;
		const float nerve = tr.courage + 0.13f * static_cast<float>(m.taunts - 1) + (isGuard ? 0.25f : 0.f) - (playerArmed ? 0.45f : 0.f);
		if (nerve > 0.8f || (m.taunts >= 3 && tr.courage > 0.5f && !playerArmed)) { t.what = TauntReaction::Fight; t.replyDelay = 0.45f; return t; }
		if (nerve < 0.34f || m.taunts >= 3) { m.threatTime = now; t.what = TauntReaction::Flee; return t; }
		t.what = TauntReaction::Argue; t.replyDelay = Rnd(rng, 0.45f, 0.8f);
		if (Placed(m.state) || busy || m.state == State::WaitKerb || m.state == State::Cross) { return t; }
		m.state = State::Chat; m.stateTime = 0.f; m.stateUntil = now + Rnd(rng, 1.8f, 2.8f);
		t.stopsToChat = true;
		return t;
	}

	constexpr bool ChatOver(const Mind& m, float distToPlayer, float now) { return now >= m.stateUntil || distToPlayer > 7.f; }

	struct EvictResult { float dashSpeed = 0.f, dashSeconds = 0.f; bool scream = false; };

	constexpr EvictResult Evicted(Mind& m, const Traits& tr, Vec3 threat, bool thrown, bool playerArmed, float now)
	{
		m.threatPos = threat; m.threatTime = now; m.evictedUntil = now + 20.f; m.nervous = true;
		m.fightsBack = tr.courage > 0.78f && !playerArmed;
		m.state = State::Stagger; m.stateTime = 0.f; m.stateUntil = now + (thrown ? 0.85f : 0.6f); m.resume = m.fightsBack ? State::Fight : State::Flee;
		return { thrown ? 3.3f : 2.6f, thrown ? 0.55f : 0.4f, thrown };
	}
	enum class StaggerNext : std::uint8_t { Still, Fight, Flee, Resume };

	constexpr StaggerNext StaggerOver(Mind& m, bool playerInVehicle, float now)
	{
		if (now < m.stateUntil) { return StaggerNext::Still; }
		if (m.resume == State::Fight && !(playerInVehicle && now < m.evictedUntil)) { return StaggerNext::Fight; }
		if (m.resume == State::Flee || m.resume == State::Fight) { return StaggerNext::Flee; }
		m.state = m.resume; m.stateTime = 0.f;
		return StaggerNext::Resume;
	}
	enum class BumpReaction : std::uint8_t { Ignored, KnockedDown, Fight, Glare, Stagger };
	struct BumpResult { BumpReaction what = BumpReaction::Ignored; float downSeconds = 0.f, dashSpeed = 0.f; bool insult = false; };

	template <class Rng>
	BumpResult Bumped(Mind& m, const Traits& tr, float closing, bool busyOrDown, float now, Rng& rng)
	{
		BumpResult b;
		if (now < m.bumpUntil || busyOrDown || Panicking(m.state) || m.state == State::Fight) { return b; }
		m.bumpUntil = now + 1.6f;
		if (closing > 5.6f && Chance(rng, 0.35f)) { b.what = BumpReaction::KnockedDown; b.downSeconds = Rnd(rng, 1.8f, 3.f); return b; }
		b.insult = Chance(rng, 0.45f);
		if (tr.courage > 0.86f && closing > 4.f && Chance(rng, 0.5f)) { b.what = BumpReaction::Fight; return b; }
		if (Placed(m.state) || m.state == State::Chat) { b.what = BumpReaction::Glare; return b; }
		b.what = BumpReaction::Stagger; b.dashSpeed = Min(1.2f + closing * 0.45f, 3.6f);
		if (m.state != State::Stagger) { m.resume = m.state; }
		m.state = State::Stagger; m.stateUntil = now + 0.7f;
		return b;
	}
	inline constexpr float kBumpDashSeconds = 0.3f, kBumpKnockImpulse = 170.f;

	struct DodgeResult { bool scream = false; bool nearMiss = false; bool staggers = false; };
	constexpr DodgeResult DodgedCar(Mind& m, float carSpeed, bool playerCar, float now)
	{
		DodgeResult d; d.scream = carSpeed > 9.f; d.nearMiss = playerCar && carSpeed > 6.f;
		if (Panicking(m.state) || m.state == State::Phone || m.state == State::Fight) { return d; }
		if (m.state != State::Stagger) { m.resume = (Placed(m.state) || m.state == State::WaitKerb || m.state == State::Chat) ? State::Idle : m.state; }
		m.state = State::Stagger; m.stateUntil = now + 0.9f; m.stateTime = 0.f;
		if (m.resume == State::Idle) { m.stateUntil = now + 1.2f; }
		d.staggers = true;
		return d;
	}

	template <class Rng>
	void StartFight(Mind& m, float now, Rng& rng)
	{
		m.state = State::Fight; m.stateTime = 0.f; m.fightNext = now + 0.6f; m.fightGiveUp = now + Rnd(rng, 12.f, 22.f); m.punchAt = 0.f; m.thinkInterval = 0.1f;
	}
	enum class FightStep : std::uint8_t { GiveUpIdle, FleeHurt, FleeFromGun, Chase, Stand };
	struct FightResult
	{
		FightStep what = FightStep::Stand;
		bool swing = false;
		bool lands = false; float damage = 0.f;
	};
	inline constexpr float kFightReach = 1.3f, kFightHitReach = 1.75f, kFightHitAngle = 50.f, kFightChaseSpeed = 4.6f, kFightImpulse = 120.f;

	template <class Rng>
	FightResult ThinkFight(Mind& m, const Traits& tr, bool playerThere, bool playerArmed, float healthFraction, float distToPlayer, float facingAngleDeg, Vec3 playerPos, float now, Rng& rng)
	{
		FightResult f;
		if (!playerThere || now > m.fightGiveUp || healthFraction < 0.4f)
		{
			m.thinkInterval = 0.2f; m.threatPos = playerPos; m.threatTime = now;
			if (healthFraction < 0.4f) { f.what = FightStep::FleeHurt; } else { m.state = State::Idle; m.stateUntil = now + 1.f; f.what = FightStep::GiveUpIdle; }
			return f;
		}
		if (playerArmed && tr.courage < 0.97f) { m.thinkInterval = 0.2f; m.threatPos = playerPos; m.threatTime = now; f.what = FightStep::FleeFromGun; return f; }
		if (distToPlayer > 16.f) { m.fightGiveUp = Min(m.fightGiveUp, now + 3.f); }
		if (distToPlayer > kFightReach) { f.what = FightStep::Chase; }
		else
		{
			f.what = FightStep::Stand;
			if (now >= m.fightNext && m.punchAt <= 0.f) { f.swing = true; m.fightNext = now + Rnd(rng, 1.f, 1.6f); m.punchAt = now + 0.22f; }
		}
		if (m.punchAt > 0.f && now >= m.punchAt)
		{
			m.punchAt = 0.f;
			if (distToPlayer < kFightHitReach && facingAngleDeg < kFightHitAngle) { f.lands = true; f.damage = Rnd(rng, 5.f, 9.f); }
		}
		return f;
	}

	enum class HurtReaction : std::uint8_t { Nothing, KnockedDown, Flee, Fight };
	struct HurtResult { HurtReaction what = HurtReaction::Nothing; float downSeconds = 0.f; bool pain = false; };

	template <class Rng>
	HurtResult OnDamage(Mind& m, const Traits& tr, const DamageInfo& d, Vec3 sourcePos, bool down, bool legHit, bool byPlayer, float health, float now, Rng& rng)
	{
		HurtResult h;
		m.threatPos = sourcePos; m.threatTime = now;
		if (d.kind == DamageKind::Vehicle) { if (!down && d.amount >= 10.f) { h.what = HurtReaction::KnockedDown; h.downSeconds = Rnd(rng, 3.f, 5.f); } return h; }
		if (d.kind == DamageKind::Explosion) { h.what = HurtReaction::KnockedDown; h.downSeconds = Rnd(rng, 3.5f, 6.f); return h; }
		h.pain = true;
		if (down) { return h; }
		if (d.kind == DamageKind::Bullet)
		{
			if (d.amount >= 30.f || health < 0.45f || (legHit && Chance(rng, 0.6f))) { h.what = HurtReaction::KnockedDown; h.downSeconds = Rnd(rng, 3.f, 5.5f); return h; }
			h.what = HurtReaction::Flee; return h;
		}
		if (d.kind == DamageKind::Melee)
		{
			if (d.impulse > 260.f || health < 0.3f) { h.what = HurtReaction::KnockedDown; h.downSeconds = Rnd(rng, 2.f, 4.f); return h; }
			if (m.state == State::Fight) { return h; }
			h.what = (byPlayer && tr.courage > 0.8f && m.state != State::Flee) ? HurtReaction::Fight : HurtReaction::Flee;
		}
		return h;
	}
	enum class GotUpNext : std::uint8_t { Fight, Flee, Idle };

	constexpr GotUpNext OnGotUp(Mind& m, Traits& tr, float health, bool playerOnFoot, float now)
	{
		if (health < 0.5f) { tr.runSpeed = Min(tr.runSpeed, 3.4f); }
		if (m.fightsBack && now < m.evictedUntil && playerOnFoot && !m.IsWitness()) { m.fightsBack = false; return GotUpNext::Fight; }
		if (now - m.threatTime < 25.f || m.IsWitness()) { return GotUpNext::Flee; }
		m.state = State::Idle; m.stateUntil = now + 1.f;
		return GotUpNext::Idle;
	}
}

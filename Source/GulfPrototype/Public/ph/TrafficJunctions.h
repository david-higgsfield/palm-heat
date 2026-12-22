#pragma once

#include "ph/TrafficDriver.h"

namespace ph::traffic
{

	enum class LightState : std::uint8_t { Red, Amber, Green };

	struct Signal
	{
		float greenTime = 16.f, amberTime = 3.f, allRedTime = 1.5f;
		float offset = 0.f;
		constexpr float Half() const { return greenTime + amberTime + allRedTime; }
		constexpr float CycleLength() const { return 2.f * Half(); }

		constexpr LightState Phase(float t, float start) const
		{
			float x = t - start; if (x < 0.f) { x += CycleLength(); }
			if (x < greenTime) { return LightState::Green; }
			if (x < greenTime + amberTime) { return LightState::Amber; }
			return LightState::Red;
		}

		static constexpr bool IsNorthSouth(Vec3 travelDir) { return Abs(travelDir.z) >= Abs(travelDir.x); }

		LightState StateFor(Vec3 travelDir, float now) const { return Phase(Repeat(now + offset, CycleLength()), IsNorthSouth(travelDir) ? 0.f : Half()); }
		bool IsGreenFor(Vec3 travelDir, float now) const { return StateFor(travelDir, now) == LightState::Green; }

		float TimeToGreen(Vec3 travelDir, float now) const
		{
			const float t = Repeat(now + offset - (IsNorthSouth(travelDir) ? 0.f : Half()), CycleLength());
			return t < greenTime ? 0.f : CycleLength() - t;
		}
	};

	inline constexpr float kSignalOffsetStep = 9.f;
	constexpr Signal SignalOf(int signalIndex) { Signal s; s.offset = kSignalOffsetStep * static_cast<float>(signalIndex); return s; }

	constexpr int SignalIndexOfJunction(int junction)
	{
		if (junction < 0 || junction >= static_cast<int>(map::Junctions.size())) { return -1; }
		const Vec3 jc = map::Junctions[static_cast<std::size_t>(junction)];
		int best = -1; float bd = 22.f * 22.f;
		for (std::size_t i = 0; i < map::SignalJunctions.size(); i++)
		{
			Vec3 d = map::SignalJunctions[i] - jc; d.y = 0.f;
			if (SqrMagnitude(d) < bd) { bd = SqrMagnitude(d); best = static_cast<int>(i); }
		}
		return best;
	}

	inline constexpr float kLongTurnGap = 5.f;
	inline bool InTheWay(int turnA, bool longA, int turnB, bool longB)
	{
		if (Conflict(turnA, turnB)) { return true; }
		if (!longA && !longB) { return false; }
		const bool sweeps = (longA && !GetTurn(turnA / 1000, turnA % 1000).straight) || (longB && !GetTurn(turnB / 1000, turnB % 1000).straight);
		return sweeps && Gap(turnA, turnB) < kLongTurnGap;
	}

	inline constexpr int kJunctionSlots = 16;

	struct JunctionState
	{
		struct Car { EntityId who = kNoEntity; int turn = 0; bool isLong = false; float asked = 0.f, since = 0.f; };
		std::array<Car, kJunctionSlots> holders{}; int holderCount = 0;
		std::array<Car, kJunctionSlots> queue{}; int queueCount = 0;
		constexpr void RemoveHolder(int i) { for (int k = i; k + 1 < holderCount; k++) { holders[static_cast<std::size_t>(k)] = holders[static_cast<std::size_t>(k + 1)]; } holderCount--; }
		constexpr void RemoveQueued(int i) { for (int k = i; k + 1 < queueCount; k++) { queue[static_cast<std::size_t>(k)] = queue[static_cast<std::size_t>(k + 1)]; } queueCount--; }
	};
	enum class SignalNow : std::uint8_t { None, Red, Green };

	template <class Alive>
	bool RequestJunction(JunctionState& s, EntityId who, bool whoLong, int fromLane, int toLane, SignalNow light, float now, Alive&& alive)
	{
		for (int i = s.holderCount - 1; i >= 0; i--) { if (!alive(s.holders[static_cast<std::size_t>(i)].who)) { s.RemoveHolder(i); } }
		for (int i = s.queueCount - 1; i >= 0; i--) { const JunctionState::Car& q = s.queue[static_cast<std::size_t>(i)]; if (!alive(q.who) || now - q.asked > 1.5f) { s.RemoveQueued(i); } }
		const int turn = Movement(fromLane, toLane);
		int qi = -1;
		for (int i = 0; i < s.queueCount; i++) { if (s.queue[static_cast<std::size_t>(i)].who == who) { qi = i; break; } }
		if (light == SignalNow::Red)
		{
			if (qi >= 0) { s.RemoveQueued(qi); }
			return false;
		}
		if (qi < 0)
		{
			if (s.queueCount >= kJunctionSlots) { return false; }
			qi = s.queueCount++;
			s.queue[static_cast<std::size_t>(qi)] = { who, turn, whoLong, now, now };
		}
		else { JunctionState::Car& q = s.queue[static_cast<std::size_t>(qi)]; q.asked = now; q.turn = turn; }

		for (int i = 0; i < s.holderCount; i++) { const JunctionState::Car& h = s.holders[static_cast<std::size_t>(i)]; if (h.who != who && InTheWay(turn, whoLong, h.turn, h.isLong)) { return false; } }

		for (int i = 0; i < qi; i++) { const JunctionState::Car& q = s.queue[static_cast<std::size_t>(i)]; if (now - q.since > 3.f && InTheWay(turn, whoLong, q.turn, q.isLong)) { return false; } }
		s.RemoveQueued(qi);
		if (s.holderCount < kJunctionSlots) { s.holders[static_cast<std::size_t>(s.holderCount++)] = { who, turn, whoLong, now, now }; }
		return true;
	}

	constexpr void ReleaseJunction(JunctionState& s, EntityId who)
	{
		for (int i = 0; i < s.holderCount; i++) { if (s.holders[static_cast<std::size_t>(i)].who == who) { s.RemoveHolder(i); return; } }
	}

	template <class At>
	bool ForeignCrossing(int junction, Vec3 heading, bool turning, EntityId self, int count, At&& at)
	{
		if (count == 0 || junction < 0 || junction >= static_cast<int>(map::Junctions.size())) { return false; }
		const Vec3 jc = map::Junctions[static_cast<std::size_t>(junction)];
		for (int i = 0; i < count; i++)
		{
			const ForeignBody rb = at(i);
			if (rb.id == kNoEntity || rb.id == self) { continue; }
			Vec3 d = rb.centerOfMass - jc;
			if (Abs(d.y) > 4.f) { continue; }
			d.y = 0.f;
			Vec3 fv = rb.velocity; fv.y = 0.f; const float sp = Length(fv);
			if (sp < 1.2f) { continue; }
			const float dist = Length(d);
			const bool coming = Dot(d, fv) < 0.f;
			if (dist > (coming ? 11.f + sp * 2.f : 7.f)) { continue; }
			const float par = Dot(fv / sp, heading);
			if (par > 0.75f || (par < -0.75f && !turning)) { continue; }
			return true;
		}
		return false;
	}

	inline constexpr int kMovingCars = 28;
	inline constexpr float kHeavyShare = 0.15f;
	inline constexpr float kParkedFill = 0.38f;
	inline constexpr int kMaxPolice = 8, kFullSoundCars = 5, kPatrolCars = 2;
	inline constexpr float kTrafficTick = 0.25f;

	template <class Roll>
	constexpr bool RetireCar(const DriverState& d, bool waiting, float carSpeedMs, float carY, bool drowned, float distToPlayer, bool visibleNear3, bool visibleNear4, float now, Roll&& roll01)
	{
		const bool gone = d.recycleRequested || drowned || carY < -12.f;
		const bool hopeless = now - d.bornTime > 20.f && carSpeedMs < 0.3f && distToPlayer > 110.f && !visibleNear3 && waiting;
		const bool stale = d.stillTime > 45.f && distToPlayer > 30.f && !visibleNear4;
		return gone || stale || (hopeless && roll01() < 0.02f);
	}

	inline constexpr float kVisibleRange = 320.f;
}

#pragma once

#include "ph/Weapons.h"

namespace ph::pickup
{
	enum class Kind : std::uint8_t { Weapon, Ammo, Health, Armor, Cash };
	inline constexpr std::array<std::string_view, 5> kKindNames = { "Weapon", "Ammo", "Health", "Armor", "Cash" };

	struct Def
	{
		Kind kind = Kind::Weapon;
		std::string_view weaponId = "pistol";
		int amount = 0;
		float radius = 1.1f;
		float respawn = 120.f;
		float lifetime = 0.f;
	};

	constexpr Def Spawned(Kind kind, std::string_view weaponId, int amount, float lifetime = 0.f)
	{
		Def d; d.kind = kind; d.weaponId = weaponId;
		if (amount > 0) { d.amount = amount; }
		if (lifetime > 0.f) { d.lifetime = lifetime; d.respawn = 0.f; }
		return d;
	}

	inline constexpr float kDropProbeUp = 0.5f, kDropProbeLength = 120.f, kDropMinFall = 0.35f;
	inline constexpr int kGroundMask = (1 << Layers::Default) | (1 << Layers::Ground) | (1 << Layers::Building);
	constexpr Vec3 DropPlace(Vec3 pos, float lifetime, bool groundHit, Vec3 groundPoint) { return (lifetime > 0.f && groundHit && pos.y - groundPoint.y > kDropMinFall) ? groundPoint : pos; }

	inline constexpr float kSettleProbeUp = 1.2f, kSettleProbeLength = 4.f, kMarkerLeanMinNormalY = 0.978f;

	constexpr std::string_view PrefabName(Kind kind, std::string_view weaponId, char* buf, std::size_t size)
	{
		const std::string_view head = kind == Kind::Weapon ? std::string_view("Pickup_Weapon_") : std::string_view("Pickup_");
		const std::string_view tail = kind == Kind::Weapon ? weaponId : kKindNames[static_cast<std::size_t>(kind)];
		std::size_t n = 0;
		for (const char ch : head) { if (n + 1 < size) { buf[n++] = ch; } }
		for (const char ch : tail) { if (n + 1 < size) { buf[n++] = ch; } }
		if (size > 0) { buf[n] = 0; }
		return { buf, n };
	}

	constexpr Vec3 GlowColor(Kind k)
	{
		switch (k)
		{
		case Kind::Weapon: return { 1.f, 0.56f, 0.12f };
		case Kind::Health: return { 0.20f, 1.f, 0.36f };
		case Kind::Armor: return { 0.22f, 0.55f, 1.f };
		case Kind::Ammo: return { 1.f, 0.86f, 0.22f };
		default: return { 0.55f, 1.f, 0.40f };
		}
	}

	enum class PromptKind : std::uint8_t { Plain, Grenades, Gun, UnknownWeapon };
	constexpr PromptKind Prompt(const Def& d)
	{
		if (d.kind != Kind::Weapon) { return PromptKind::Plain; }
		if (weapon::IsGrenade(d.weaponId)) { return PromptKind::Grenades; }
		return weapon::Get(d.weaponId) ? PromptKind::Gun : PromptKind::UnknownWeapon;
	}
	inline constexpr float kInteractPointUp = 0.6f;

	struct State
	{
		float hiddenUntil = -1.f;
		float born = 0.f;
		float phase = 0.f;
		float nextCull = 0.f;
		bool nearVisual = true, nearGlow = true;
		float beamNow = 1.f;
	};
	constexpr bool Present(const State& s) { return s.hiddenUntil < 0.f; }

	inline constexpr float kTakeHeight = 2.2f;
	constexpr bool TouchedBy(const Def& d, const State& s, Vec3 pickupPos, Vec3 playerPos, bool playerExists, bool playerDead, bool playerInVehicle)
	{
		if (!Present(s) || !playerExists || playerDead || playerInVehicle) { return false; }
		const Vec3 to = playerPos - pickupPos;
		return to.x * to.x + to.z * to.z < d.radius * d.radius && Abs(to.y) < kTakeHeight;
	}

	struct TakeResult
	{
		bool taken = false;
		int added = 0;
		int drawSlot = 0;
		bool gunNameOnly = false;
		bool destroy = false;
		float noticeSeconds = 0.f;
	};
	inline constexpr float kPickupSoundVolume = 0.8f;
	inline constexpr int kDefaultGrenades = 2, kDefaultAmmoMagazines = 2, kDefaultHealth = 50, kDefaultArmor = 100, kDefaultCash = 250;
	inline constexpr float kDestroyDelay = 0.1f;

	constexpr TakeResult Take(const Def& d, State& s, weapon::Inventory& inv, HealthState& health, int& money, float now, bool levelJustLoaded = false)
	{
		TakeResult r;
		switch (d.kind)
		{
		case Kind::Weapon:
			if (weapon::IsGrenade(d.weaponId))
			{
				if (inv.grenades >= weapon::GrenadeMax) { return r; }
				inv.grenades = weapon::GrenadesAfterGive(inv.grenades, d.amount > 0 ? d.amount : kDefaultGrenades);
				r.added = inv.grenades;
			}
			else
			{

				const int room = weapon::AmmoRoomById(inv, d.weaponId);
				if (room == 0) { return r; }
				r.drawSlot = weapon::GiveById(inv, d.weaponId, d.amount > 0 ? d.amount : -1, levelJustLoaded);
				if (room > 0) { r.added = room - weapon::AmmoRoomById(inv, d.weaponId); } else { r.gunNameOnly = true; }
			}
			r.noticeSeconds = 2.f;
			break;
		case Kind::Ammo:
			r.added = weapon::GiveAmmoAll(inv, static_cast<float>(d.amount > 0 ? d.amount : kDefaultAmmoMagazines));
			if (r.added <= 0) { return TakeResult{}; }
			r.noticeSeconds = 1.5f;
			break;
		case Kind::Health:
			if (health.current >= health.max - 0.5f) { return r; }
			Heal(health, static_cast<float>(d.amount > 0 ? d.amount : kDefaultHealth));
			r.noticeSeconds = 1.5f;
			break;
		case Kind::Armor:
			if (health.armor >= 99.5f) { return r; }
			health.armor = Min(100.f, health.armor + static_cast<float>(d.amount > 0 ? d.amount : kDefaultArmor));
			r.noticeSeconds = 1.5f;
			break;
		case Kind::Cash:
			r.added = d.amount > 0 ? d.amount : kDefaultCash;
			money += r.added;
			r.noticeSeconds = 1.5f;
			break;
		}
		r.taken = true;
		s.hiddenUntil = now + d.respawn;
		r.destroy = d.respawn <= 0.f;
		return r;
	}

	constexpr bool ComesBack(const Def& d, State& s, float now)
	{
		if (Present(s) || !(d.respawn > 0.f && now > s.hiddenUntil)) { return false; }
		s.hiddenUntil = -1.f;
		return true;
	}

	constexpr bool Expired(const Def& d, const State& s, float now) { return d.lifetime > 0.f && now - s.born > d.lifetime; }

	constexpr float DropScale(float age)
	{
		float k = Clamp01(age / 0.25f); k = 1.f - (1.f - k) * (1.f - k);
		return Lerp(0.2f, 1.f, k);
	}

	inline bool DropBlinkOff(const Def& d, const State& s, float now) { return d.lifetime > 0.f && d.lifetime - (now - s.born) < 6.f && Repeat(now * 5.f, 1.f) > 0.6f; }

	inline constexpr float kVisualFar = 60.f, kMarkerFar = 150.f;
	inline constexpr float kCullEvery = 0.5f;

	constexpr void Cull(State& s, float cameraDistance, float now)
	{
		s.nextCull = now + kCullEvery;
		s.nearVisual = cameraDistance < (s.nearVisual ? kVisualFar * 1.08f : kVisualFar);
		s.nearGlow = cameraDistance < (s.nearGlow ? kMarkerFar * 1.05f : kMarkerFar);
	}
	inline constexpr float kSpinDegPerSecond = 64.f, kBobAmplitude = 0.05f, kBobRate = 2.2f;
	inline constexpr float kRingDegPerSecond = -26.f, kRingPulse = 0.05f, kRingPulseRate = 2.6f;
	inline float BobOffset(const State& s, float now) { return Sin(now * kBobRate + s.phase) * kBobAmplitude; }
	inline float RingScale(const State& s, float now) { return 1.f + kRingPulse * Sin(now * kRingPulseRate + s.phase); }

	inline constexpr float kBeamGone = 0.9f, kBeamFull = 2.2f, kBeamHeight = 3.f;
	inline float BeamWanted(Vec3 pickupPos, Vec3 heroPos)
	{
		const Vec3 to = heroPos - pickupPos;
		const float dist = Abs(to.y) < kBeamHeight ? Sqrt(to.x * to.x + to.z * to.z) : 100.f;
		return Clamp01((dist - kBeamGone) / (kBeamFull - kBeamGone));
	}

	constexpr bool BeamUpdate(State& s, float wanted)
	{
		const bool end = wanted <= 0.f || wanted >= 1.f;
		if (wanted == s.beamNow || (!end && Abs(wanted - s.beamNow) < 0.02f)) { return false; }
		s.beamNow = wanted;
		return true;
	}

	constexpr bool ModelShown(const State& s, bool blinkOff) { return Present(s) && s.nearVisual && !blinkOff; }
	constexpr bool MarkerShown(const State& s, bool cardUp) { return Present(s) && s.nearGlow && !cardUp; }
}

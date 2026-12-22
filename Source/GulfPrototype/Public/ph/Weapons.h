#pragma once

#include "ph/Contracts.h"

#include <array>
#include <span>

namespace ph::weapon
{
	enum class FireMode : std::uint8_t { Semi, Auto, Pump };

	struct WeaponDef
	{
		std::string_view id{}, displayName{};
		WeaponClass cls = WeaponClass::None;
		int slot = 0;
		FireMode mode = FireMode::Semi;
		float damage = 0, headMult = 3.f, limbMult = 0.75f;
		float rpm = 0;

		int magSize = 0, startReserve = 0, maxReserve = 0, pellets = 1;
		float reloadTime = 0;
		bool shellByShell = false;
		float range = 0, falloffStart = 0, falloffEnd = 0, minDamageFrac = 0.4f;
		float spreadHip = 0, spreadAim = 0, spreadMove = 0, spreadPerShot = 0, spreadMax = 0, spreadRecover = 0;
		float pelletSpread = 0;
		float impulse = 0;
		float loudness = 0;
		std::string_view sfxShot{}, sfxShotAlt{}, sfxReload{}, fxMuzzle{}, fxShell{};
		float sfxPitch = 1.f;
		float tracerChance = 0;
		float aimFovScale = 0.75f;
		bool twoHanded = false;
		Vec3 holsterPos{};

		Vec3 support{}, supportFingers{};
		float sightHeight = 0, gripToEye = 0;
		float aiSpread = 3.5f;

		float recoilPitch = 0, recoilYaw = 0, recoilAimMul = 0.7f;
		std::span<const float> patternPitch{}, patternYaw{};
		float fovPunch = 0.6f, fovPunchTime = 0.07f;
		float shake = 0.25f, shakeTime = 0.08f;
		float bloom = 0.6f;
		float fpRecoilBack = 0.045f, fpRecoilUp = 4.5f;
		float tpRecoilBack = 0.03f, tpRecoilUp = 8.f;
		float flashLightMul = 1.f;

		float slideTravel = 0, pumpTravel = 0;
		bool dropsMag = true;

		std::string_view projectile{};
		float splashRadius = 0, splashDamage = 0;

		constexpr float FireInterval() const { return 60.f / Max(1.f, rpm); }
		constexpr bool IsProjectile() const { return !projectile.empty(); }
	};

	inline constexpr std::array<float, 10> kAutoPitch = { 1.f, 1.15f, 1.3f, 1.35f, 1.3f, 1.15f, 1.f, 0.9f, 0.85f, 0.8f };
	inline constexpr std::array<float, 10> kSmgYaw = { 0.2f, -0.5f, 0.7f, 0.9f, -0.4f, -1.f, -0.8f, 0.5f, 1.f, -0.3f };
	inline constexpr std::array<float, 10> kRifleYaw = { 0.1f, 0.4f, -0.3f, 0.8f, 1.f, 0.6f, -0.7f, -1.f, -0.5f, 0.6f };

	inline constexpr int SlotCount = 6;

	inline constexpr std::array<WeaponDef, SlotCount> All = {
		[] {
			WeaponDef d{};
			d.id = "pistol"; d.displayName = "KESTREL 9"; d.cls = WeaponClass::Pistol; d.slot = 1; d.mode = FireMode::Semi;
			d.damage = 27.f; d.headMult = 3.2f; d.rpm = 420.f; d.magSize = 15; d.startReserve = 45; d.maxReserve = 180; d.reloadTime = 1.55f;
			d.range = 90.f; d.falloffStart = 25.f; d.falloffEnd = 60.f;
			d.spreadHip = 1.5f; d.spreadAim = 0.45f; d.spreadMove = 1.2f; d.spreadPerShot = 0.9f; d.spreadMax = 4.2f; d.spreadRecover = 7.f;
			d.impulse = 38.f; d.loudness = 60.f;
			d.sfxShot = "pistol_shot"; d.sfxReload = "pistol_reload"; d.fxMuzzle = "muzzle_pistol"; d.fxShell = "shell_pistol"; d.tracerChance = 0.3f;
			d.aimFovScale = 0.8f; d.twoHanded = false; d.support = { -0.03f, -0.03f, 0.f }; d.supportFingers = { 0.f, -0.66f, 0.75f }; d.aiSpread = 4.f;
			d.recoilPitch = 2.1f; d.recoilYaw = 0.6f; d.fovPunch = 1.0f; d.fovPunchTime = 0.07f; d.shake = 0.28f; d.shakeTime = 0.09f; d.bloom = 0.8f;
			d.fpRecoilBack = 0.05f; d.fpRecoilUp = 7.f; d.tpRecoilBack = 0.035f; d.tpRecoilUp = 14.f; d.slideTravel = 0.032f;
			return d;
		}(),
		[] {
			WeaponDef d{};
			d.id = "revolver"; d.displayName = "BISHOP .357"; d.cls = WeaponClass::Pistol; d.slot = 2; d.mode = FireMode::Semi;
			d.damage = 58.f; d.headMult = 3.f; d.rpm = 150.f; d.magSize = 6; d.startReserve = 18; d.maxReserve = 90; d.reloadTime = 2.5f;
			d.range = 110.f; d.falloffStart = 35.f; d.falloffEnd = 80.f;
			d.spreadHip = 1.3f; d.spreadAim = 0.3f; d.spreadMove = 1.3f; d.spreadPerShot = 2.2f; d.spreadMax = 5.f; d.spreadRecover = 5.f;
			d.impulse = 70.f; d.loudness = 80.f;
			d.sfxShot = "revolver_shot"; d.sfxShotAlt = "pistol_shot"; d.sfxPitch = 0.82f; d.sfxReload = "revolver_reload"; d.fxMuzzle = "muzzle_shotgun"; d.fxShell = ""; d.tracerChance = 0.5f;
			d.aimFovScale = 0.76f; d.twoHanded = false; d.support = { -0.028f, -0.028f, -0.002f }; d.supportFingers = { 0.f, -0.66f, 0.75f }; d.aiSpread = 3.5f;
			d.recoilPitch = 4.2f; d.recoilYaw = 1.0f; d.fovPunch = 2.0f; d.fovPunchTime = 0.09f; d.shake = 0.5f; d.shakeTime = 0.12f; d.bloom = 1.6f;
			d.fpRecoilBack = 0.075f; d.fpRecoilUp = 15.f; d.tpRecoilBack = 0.05f; d.tpRecoilUp = 26.f; d.flashLightMul = 1.4f; d.dropsMag = false;
			return d;
		}(),
		[] {
			WeaponDef d{};
			d.id = "smg"; d.displayName = "CORAL SMG"; d.cls = WeaponClass::SMG; d.slot = 3; d.mode = FireMode::Auto;
			d.damage = 18.f; d.headMult = 2.6f; d.rpm = 860.f; d.magSize = 30; d.startReserve = 90; d.maxReserve = 360; d.reloadTime = 2.0f;
			d.range = 80.f; d.falloffStart = 18.f; d.falloffEnd = 50.f;
			d.spreadHip = 2.1f; d.spreadAim = 0.85f; d.spreadMove = 1.4f; d.spreadPerShot = 0.34f; d.spreadMax = 5.2f; d.spreadRecover = 8.f;
			d.impulse = 26.f; d.loudness = 65.f;
			d.sfxShot = "smg_shot"; d.sfxReload = "smg_reload"; d.fxMuzzle = "muzzle_rifle"; d.fxShell = "shell_pistol"; d.tracerChance = 0.5f;
			d.aimFovScale = 0.78f; d.twoHanded = true; d.sightHeight = 0.178f; d.gripToEye = 0.19f; d.holsterPos = { 0.f, -0.04f, -0.15f }; d.support = { -0.016f, 0.03f, 0.26f }; d.supportFingers = { 0.f, 0.35f, 0.94f }; d.aiSpread = 5.f;
			d.recoilPitch = 0.8f; d.recoilYaw = 0.42f; d.patternPitch = kAutoPitch; d.patternYaw = kSmgYaw; d.fovPunch = 0.55f; d.fovPunchTime = 0.05f; d.shake = 0.2f; d.shakeTime = 0.06f; d.bloom = 0.35f;
			d.fpRecoilBack = 0.026f; d.fpRecoilUp = 2.4f; d.tpRecoilBack = 0.02f; d.tpRecoilUp = 4.f; d.slideTravel = 0.03f;
			return d;
		}(),
		[] {
			WeaponDef d{};
			d.id = "rifle"; d.displayName = "HAVOC AR"; d.cls = WeaponClass::Rifle; d.slot = 4; d.mode = FireMode::Auto;
			d.damage = 31.f; d.headMult = 3.f; d.rpm = 660.f; d.magSize = 30; d.startReserve = 90; d.maxReserve = 270; d.reloadTime = 2.3f;
			d.range = 160.f; d.falloffStart = 50.f; d.falloffEnd = 120.f;
			d.spreadHip = 1.9f; d.spreadAim = 0.32f; d.spreadMove = 1.6f; d.spreadPerShot = 0.3f; d.spreadMax = 4.6f; d.spreadRecover = 6.5f;
			d.impulse = 48.f; d.loudness = 90.f;
			d.sfxShot = "rifle_shot"; d.sfxReload = "rifle_reload"; d.fxMuzzle = "muzzle_rifle"; d.fxShell = "shell_rifle"; d.tracerChance = 0.5f;
			d.aimFovScale = 0.68f; d.twoHanded = true; d.sightHeight = 0.195f; d.gripToEye = 0.24f; d.holsterPos = { 0.f, -0.02f, -0.152f }; d.support = { 0.f, 0.097f, 0.33f }; d.aiSpread = 3.2f;
			d.recoilPitch = 1.25f; d.recoilYaw = 0.5f; d.patternPitch = kAutoPitch; d.patternYaw = kRifleYaw; d.fovPunch = 0.85f; d.fovPunchTime = 0.055f; d.shake = 0.3f; d.shakeTime = 0.07f; d.bloom = 0.4f;
			d.fpRecoilBack = 0.036f; d.fpRecoilUp = 3.f; d.tpRecoilBack = 0.028f; d.tpRecoilUp = 5.f; d.flashLightMul = 1.2f; d.slideTravel = 0.035f;
			return d;
		}(),
		[] {
			WeaponDef d{};
			d.id = "shotgun"; d.displayName = "BRUTE 12"; d.cls = WeaponClass::Shotgun; d.slot = 5; d.mode = FireMode::Pump;
			d.damage = 15.f; d.headMult = 2.f; d.rpm = 68.f; d.magSize = 6; d.startReserve = 18; d.maxReserve = 72; d.reloadTime = 0.52f; d.shellByShell = true; d.pellets = 9;
			d.range = 45.f; d.falloffStart = 7.f; d.falloffEnd = 26.f; d.minDamageFrac = 0.15f;
			d.spreadHip = 0.9f; d.spreadAim = 0.5f; d.spreadMove = 0.8f; d.spreadPerShot = 1.2f; d.spreadMax = 3.f; d.spreadRecover = 5.f; d.pelletSpread = 3.1f;
			d.impulse = 26.f; d.loudness = 85.f;
			d.sfxShot = "shotgun_shot"; d.sfxReload = "shotgun_reload"; d.fxMuzzle = "muzzle_shotgun"; d.fxShell = "shell_shotgun"; d.tracerChance = 0.f;
			d.aimFovScale = 0.82f; d.twoHanded = true; d.sightHeight = 0.10f; d.gripToEye = 0.25f; d.holsterPos = { 0.f, -0.03f, -0.143f }; d.support = { 0.f, 0.02f, 0.44f }; d.aiSpread = 3.f;
			d.recoilPitch = 4.6f; d.recoilYaw = 1.3f; d.fovPunch = 2.6f; d.fovPunchTime = 0.11f; d.shake = 0.75f; d.shakeTime = 0.2f; d.bloom = 2.2f;
			d.fpRecoilBack = 0.11f; d.fpRecoilUp = 11.f; d.tpRecoilBack = 0.07f; d.tpRecoilUp = 16.f; d.flashLightMul = 1.6f; d.pumpTravel = 0.07f; d.dropsMag = false;
			return d;
		}(),
		[] {
			WeaponDef d{};
			d.id = "rpg"; d.displayName = "BULLHORN RPG"; d.cls = WeaponClass::Launcher; d.slot = 6; d.mode = FireMode::Semi;
			d.damage = 0.f; d.rpm = 40.f; d.magSize = 1; d.startReserve = 3; d.maxReserve = 10; d.reloadTime = 2.9f;
			d.range = 400.f; d.falloffStart = 400.f; d.falloffEnd = 400.f;
			d.spreadHip = 1.2f; d.spreadAim = 0.3f; d.spreadMove = 1.5f; d.spreadPerShot = 0.f; d.spreadMax = 3.f; d.spreadRecover = 5.f;
			d.impulse = 0.f; d.loudness = 140.f;
			d.sfxShot = "rocket_launch"; d.sfxShotAlt = "shotgun_shot"; d.sfxPitch = 0.62f; d.sfxReload = "rifle_reload"; d.fxMuzzle = "muzzle_shotgun"; d.fxShell = ""; d.tracerChance = 0.f;
			d.aimFovScale = 0.72f; d.twoHanded = true; d.sightHeight = 0.115f; d.gripToEye = 0.30f; d.holsterPos = { 0.f, -0.05f, -0.185f }; d.support = { 0.f, 0.085f, 0.22f }; d.aiSpread = 2.f;
			d.recoilPitch = 5.5f; d.recoilYaw = 1.6f; d.fovPunch = 4.5f; d.fovPunchTime = 0.22f; d.shake = 1.6f; d.shakeTime = 0.45f; d.bloom = 3.f;
			d.fpRecoilBack = 0.14f; d.fpRecoilUp = 9.f; d.tpRecoilBack = 0.1f; d.tpRecoilUp = 12.f; d.flashLightMul = 2.5f; d.dropsMag = false;
			d.projectile = "rocket"; d.splashRadius = 9.f; d.splashDamage = 700.f;
			return d;
		}(),
	};

	inline constexpr float MeleeDamage = 18.f, MeleeRange = 1.35f, MeleeRadius = 0.38f, MeleeCooldown = 0.6f, MeleeWindup = 0.16f, MeleeImpulse = 140.f;

	inline constexpr int GrenadeStart = 3, GrenadeMax = 8;
	inline constexpr float GrenadeFuse = 3.f, GrenadeThrowSpeed = 15.5f, GrenadeRadius = 8.f, GrenadeDamage = 300.f, GrenadeWindup = 0.24f, GrenadeCooldown = 0.9f;

	namespace detail
	{
		constexpr char Lower(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
		constexpr bool EqualsNoCase(std::string_view a, std::string_view b)
		{
			if (a.size() != b.size()) { return false; }
			for (std::size_t i = 0; i < a.size(); i++) { if (Lower(a[i]) != Lower(b[i])) { return false; } }
			return true;
		}
		constexpr bool ContainsNoCase(std::string_view text, std::string_view part)
		{
			if (part.empty()) { return true; }
			if (text.size() < part.size()) { return false; }
			for (std::size_t i = 0; i + part.size() <= text.size(); i++) { if (EqualsNoCase(text.substr(i, part.size()), part)) { return true; } }
			return false;
		}
	}

	constexpr const WeaponDef* Get(std::string_view id)
	{
		if (id.empty()) { return nullptr; }
		if (detail::EqualsNoCase(id, "launcher") || detail::EqualsNoCase(id, "rocket") || detail::EqualsNoCase(id, "rocketlauncher")) { id = "rpg"; }
		if (detail::EqualsNoCase(id, "pistol2") || detail::EqualsNoCase(id, "magnum")) { id = "revolver"; }
		for (const WeaponDef& d : All) { if (detail::EqualsNoCase(d.id, id)) { return &d; } }
		return nullptr;
	}
	constexpr const WeaponDef* BySlot(int slot)
	{
		for (const WeaponDef& d : All) { if (d.slot == slot) { return &d; } }
		return nullptr;
	}
	constexpr bool IsGrenade(std::string_view id)
	{
		return !id.empty() && (detail::EqualsNoCase(id, "grenade") || detail::EqualsNoCase(id, "grenades") || detail::EqualsNoCase(id, "frag"));
	}

	enum class HitZone : std::uint8_t { Body, Head, Limb };

	constexpr HitZone ZoneOfHitBox(std::string_view boxName)
	{
		using detail::ContainsNoCase;
		if (ContainsNoCase(boxName, "Head") || ContainsNoCase(boxName, "Neck")) { return HitZone::Head; }
		if (ContainsNoCase(boxName, "Arm") || ContainsNoCase(boxName, "Leg") || ContainsNoCase(boxName, "Hand") || ContainsNoCase(boxName, "Foot") || ContainsNoCase(boxName, "Shoulder")) { return HitZone::Limb; }
		return HitZone::Body;
	}

	constexpr float DamageFalloff(const WeaponDef& d, float dist)
	{
		return dist <= d.falloffStart ? 1.f : (dist >= d.falloffEnd ? d.minDamageFrac : Lerp(1.f, d.minDamageFrac, (dist - d.falloffStart) / Max(0.01f, d.falloffEnd - d.falloffStart)));
	}

	constexpr float HitDamage(const WeaponDef& d, float dist, HitZone zone, float damageMul = 1.f)
	{
		float dmg = d.damage * damageMul * DamageFalloff(d, dist);
		if (zone == HitZone::Head) { dmg *= d.headMult; }
		else if (zone == HitZone::Limb) { dmg *= d.limbMult; }
		return dmg;
	}

	constexpr float BaseSpread(const WeaponDef& d, bool wantAim, float horizontalSpeed, bool grounded, bool crouching)
	{
		float s = (wantAim ? d.spreadAim : d.spreadHip) + d.spreadMove * Clamp01(horizontalSpeed / 5.f) + (grounded ? 0.f : 1.5f);
		if (crouching) { s *= 0.75f; }
		return s;
	}

	constexpr float SpreadRecover(const WeaponDef& d, float spreadCur, float baseSpread, float dt) { return Max(baseSpread, spreadCur - d.spreadRecover * dt); }

	constexpr float SpreadAfterShot(const WeaponDef& d, float spreadCur) { return Min(d.spreadMax, spreadCur + d.spreadPerShot); }

	constexpr float BloomDecay(float bloom, float dt) { return Max(0.f, bloom - (4.f + bloom * 9.f) * dt); }
	constexpr float BloomAfterShot(const WeaponDef& d, float bloom) { return Min(6.f, bloom + d.bloom); }

	constexpr float ShotCone(const WeaponDef& d, float spreadCur, bool isPlayer, float aiSpreadMul = 1.f)
	{
		return spreadCur + (isPlayer ? 0.f : d.aiSpread * aiSpreadMul) + (d.pellets > 1 ? d.pelletSpread : 0.f);
	}

	inline Vec3 SpreadDirection(Vec3 dir, float coneDeg, Vec2 disc)
	{
		if (coneDeg <= 0.001f) { return dir; }
		const float k = Tan(coneDeg * kDeg2Rad);
		Vec3 right = Cross(kUp, dir);
		if (SqrMagnitude(right) < 1e-5f) { right = kRight; }
		right = Normalized(right);
		const Vec3 up = Cross(dir, right);
		return Normalized(dir + right * (disc.x * k) + up * (disc.y * k));
	}

	constexpr float BurstResetTime(const WeaponDef& d) { return Max(0.28f, d.FireInterval() * 2.4f); }

	struct RecoilKick { float pitch = 0, yaw = 0, fovPunch = 0; };

	constexpr RecoilKick Recoil(const WeaponDef& d, int burstIndex, bool aimingDownSights, bool crouching, float yawJitter, float yawRandom, float pitchRandom)
	{
		const float pp = !d.patternPitch.empty() ? d.patternPitch[static_cast<std::size_t>(MinI(burstIndex, static_cast<int>(d.patternPitch.size()) - 1))] : 1.f;
		const float py = !d.patternYaw.empty() ? d.patternYaw[static_cast<std::size_t>(burstIndex) % d.patternYaw.size()] + yawJitter : yawRandom;
		float m = aimingDownSights ? d.recoilAimMul : 1.f;
		if (crouching) { m *= 0.8f; }
		RecoilKick k{};
		k.pitch = d.recoilPitch * pp * m * pitchRandom;
		k.yaw = d.recoilYaw * py * m;
		k.fovPunch = d.fovPunch * (m < 1.f ? 0.75f : 1.f);
		return k;
	}

	constexpr float TpKickBackSpeed(const WeaponDef& d) { return d.tpRecoilBack * 44.f; }
	constexpr float TpKickUpSpeed(const WeaponDef& d) { return d.tpRecoilUp * 40.f; }

	constexpr float NextShotDelay(const WeaponDef& d, bool isPlayer, float r) { return d.FireInterval() * ((isPlayer || d.mode == FireMode::Auto) ? 1.f : r); }

	struct Ammo { bool owned = false; int mag = 0, reserve = 0; };

	constexpr void Give(const WeaponDef& d, Ammo& a, int ammo = -1)
	{
		if (!a.owned) { a.owned = true; a.mag = d.magSize; a.reserve = MinI(d.maxReserve, ammo < 0 ? d.startReserve : ammo); }
		else { a.reserve = MinI(d.maxReserve, a.reserve + (ammo < 0 ? d.magSize * 2 : ammo)); }
	}

	constexpr int AmmoRoom(const WeaponDef& d, const Ammo& a) { return a.owned ? MaxI(0, d.maxReserve - a.reserve) : -1; }

	constexpr bool CanReload(const WeaponDef& d, const Ammo& a, bool infiniteReserve = false) { return a.mag < d.magSize && (a.reserve > 0 || infiniteReserve); }

	constexpr float ReloadDuration(const WeaponDef& d, const Ammo& a) { return d.shellByShell ? d.reloadTime * static_cast<float>(d.magSize - a.mag) : d.reloadTime; }

	constexpr bool ReloadStep(const WeaponDef& d, Ammo& a, bool infiniteReserve = false)
	{
		if (d.shellByShell)
		{
			a.mag++;
			if (!infiniteReserve) { a.reserve--; }
			return a.mag < d.magSize && (a.reserve > 0 || infiniteReserve);
		}
		const int need = d.magSize - a.mag, take = infiniteReserve ? need : MinI(need, a.reserve);
		a.mag += take;
		if (!infiniteReserve) { a.reserve -= take; }
		return false;
	}

	inline constexpr float PumpAfterReload = 0.15f, FireAfterPumpReload = 0.45f;

	constexpr float MagDropDelay(const WeaponDef& d) { return Min(0.3f, d.reloadTime * 0.18f); }

	constexpr int RoundToInt(float v)
	{
		const float f = static_cast<float>(static_cast<int>(v)) - ((v < 0.f && static_cast<float>(static_cast<int>(v)) != v) ? 1.f : 0.f);
		const float frac = v - f;
		const int lo = static_cast<int>(f);
		if (frac > 0.5f) { return lo + 1; }
		if (frac < 0.5f) { return lo; }
		return (lo % 2 == 0) ? lo : lo + 1;
	}

	constexpr int GiveMagazines(const WeaponDef& d, Ammo& a, float magazines = 2.f)
	{
		if (!a.owned) { return 0; }
		const int to = MinI(d.maxReserve, a.reserve + MaxI(1, RoundToInt(static_cast<float>(d.magSize) * magazines)));
		const int added = MaxI(0, to - a.reserve);
		a.reserve = MaxI(a.reserve, to);
		return added;
	}

	constexpr int GrenadesAfterGive(int have, int n = 2) { return ClampI(have + n, 0, GrenadeMax); }

	struct Inventory
	{
		std::array<Ammo, SlotCount + 1> slots{};
		int grenades = 0;
		int current = 0;
		int lastArmed = 0;
	};

	constexpr int GiveById(Inventory& inv, std::string_view id, int ammo = -1, bool levelJustLoaded = false)
	{
		if (IsGrenade(id)) { inv.grenades = GrenadesAfterGive(inv.grenades, ammo < 0 ? 2 : ammo); return 0; }
		const WeaponDef* d = Get(id);
		if (!d) { return 0; }
		Ammo& a = inv.slots[static_cast<std::size_t>(d->slot)];
		const bool had = a.owned;
		Give(*d, a, ammo);
		if (had) { return 0; }
		if (inv.current == 0 && !levelJustLoaded) { return d->slot; }
		if (inv.lastArmed == 0) { inv.lastArmed = d->slot; }
		return 0;
	}

	constexpr int AmmoRoomById(const Inventory& inv, std::string_view id)
	{
		const WeaponDef* d = Get(id);
		return d ? AmmoRoom(*d, inv.slots[static_cast<std::size_t>(d->slot)]) : -1;
	}

	constexpr int GiveAmmoAll(Inventory& inv, float magazines = 2.f)
	{
		int added = 0;
		for (const WeaponDef& d : All) { added += GiveMagazines(d, inv.slots[static_cast<std::size_t>(d.slot)], magazines); }
		return added;
	}

	constexpr void ArmFull(Inventory& inv)
	{
		for (const WeaponDef& d : All)
		{
			Ammo& a = inv.slots[static_cast<std::size_t>(d.slot)];
			a.owned = true; a.mag = d.magSize; a.reserve = MaxI(a.reserve, MinI(d.maxReserve, d.startReserve));
		}
		inv.grenades = GrenadeMax;
		if (inv.lastArmed <= 0 || !inv.slots[static_cast<std::size_t>(inv.lastArmed)].owned) { inv.lastArmed = 1; }
	}

	constexpr void RemoveAll(Inventory& inv) { inv = Inventory{}; }
	inline constexpr float RearmAfter = 1.2f;

	inline constexpr float ExplosionDefaultRadius = 7.f, ExplosionDefaultDamage = 220.f;

	inline constexpr int ExplosionMask = (1 << Layers::Character) | (1 << Layers::Ragdoll) | (1 << Layers::Vehicle) | (1 << Layers::Props) | (1 << Layers::Debris) | (1 << Layers::Default);

	constexpr float ExplosionFalloff(float dist, float radius) { return Clamp01(1.f - dist / radius); }

	inline DamageInfo ExplosionHit(Vec3 to, float radius, float damage)
	{
		const float dist = Length(to), k = ExplosionFalloff(dist, radius);
		const Vec3 dir = dist > 0.05f ? to / dist : kUp;
		DamageInfo info{};
		info.amount = damage * k; info.kind = DamageKind::Explosion; info.normal = -dir; info.direction = Normalized(dir + kUp * 0.35f); info.impulse = 900.f * k;
		return info;
	}

	constexpr float ExplosionPushImpulse(float mass, bool isVehicle, bool big)
	{
		const float imp = isVehicle ? Min(mass * 9.f, 26000.f) : Min(mass * 9.f, 60.f + mass * 3.f);
		return imp * (big ? 1.f : 0.5f);
	}
	inline constexpr float ExplosionUpwardsModifier = 0.6f;

	constexpr float ExplosionShake(bool big) { return big ? 2.6f : 1.4f; }
	constexpr float ExplosionShakeTime(bool big) { return big ? 0.7f : 0.4f; }
}

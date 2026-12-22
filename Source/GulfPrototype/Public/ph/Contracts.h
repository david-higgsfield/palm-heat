#pragma once

#include "ph/Core.h"

#include <array>

namespace ph
{

	using EntityId = std::uint32_t;
	inline constexpr EntityId kNoEntity = 0;

	namespace Layers
	{
		inline constexpr int Default = 0, TransparentFX = 1, IgnoreRaycast = 2, Water = 4, UI = 5;
		inline constexpr int Ground = 6;
		inline constexpr int Building = 7;
		inline constexpr int Vehicle = 8;
		inline constexpr int Character = 9;
		inline constexpr int Ragdoll = 10;
		inline constexpr int Props = 11;
		inline constexpr int Detail = 12;
		inline constexpr int Trigger = 13;
		inline constexpr int Debris = 14;
		inline constexpr int VehicleWheel = 15;
		inline constexpr int PlayerBody = 16;
		inline constexpr int FirstPerson = 17;
		inline constexpr int NoCamCollide = 18;

		inline constexpr int WalkMask = (1 << Default) | (1 << Ground) | (1 << Building) | (1 << Props) | (1 << Vehicle) | (1 << NoCamCollide);
		inline constexpr int StaticMask = (1 << Default) | (1 << Ground) | (1 << Building) | (1 << Props) | (1 << NoCamCollide);
		inline constexpr int CameraMask = (1 << Default) | (1 << Ground) | (1 << Building) | (1 << Vehicle);

		inline constexpr int ShootMask = (1 << Default) | (1 << Ground) | (1 << Building) | (1 << Props) | (1 << Vehicle) | (1 << Ragdoll) | (1 << Debris) | (1 << NoCamCollide) | (1 << Water);
		inline constexpr int VehicleGroundMask = (1 << Default) | (1 << Ground) | (1 << Building) | (1 << Props);
	}

	enum class SurfaceType : std::uint8_t { Asphalt, Concrete, Sand, Grass, Wood, Metal, Glass, Water, Flesh, Foliage, Plaster, Dirt, Rubber, Plastic };
	inline constexpr int kSurfaceTypeCount = 14;

	inline constexpr std::array<std::string_view, kSurfaceTypeCount> kSurfaceNames = {
		"Asphalt", "Concrete", "Sand", "Grass", "Wood", "Metal", "Glass", "Water", "Flesh", "Foliage", "Plaster", "Dirt", "Rubber", "Plastic" };
	constexpr std::string_view SurfaceName(SurfaceType s) { return kSurfaceNames[static_cast<std::size_t>(s)]; }

	inline constexpr std::array<std::string_view, kSurfaceTypeCount> kImpactFxIds = {
		"impact_asphalt", "impact_concrete", "impact_sand", "impact_grass", "impact_wood", "impact_metal", "impact_glass", "impact_water",
		"impact_flesh", "impact_foliage", "impact_plaster", "impact_dirt", "impact_rubber", "impact_plastic" };
	constexpr std::string_view ImpactFxId(SurfaceType s) { return kImpactFxIds[static_cast<std::size_t>(s)]; }

	constexpr SurfaceType SurfaceOfLayer(int layer)
	{
		if (layer == Layers::Vehicle) { return SurfaceType::Metal; }
		if (layer == Layers::Character || layer == Layers::Ragdoll) { return SurfaceType::Flesh; }
		if (layer == Layers::Water) { return SurfaceType::Water; }
		if (layer == Layers::Building) { return SurfaceType::Plaster; }
		return SurfaceType::Concrete;
	}

	enum class DamageKind : std::uint8_t { Bullet, Melee, Explosion, Vehicle, Fall, Fire, Drown };

	struct DamageInfo
	{
		float amount = 0.f;
		DamageKind kind = DamageKind::Bullet;
		Vec3 point{}, normal{}, direction{};
		float impulse = 0.f;
		EntityId source = kNoEntity;
		EntityId hitPart = kNoEntity;
	};

	enum class CrimeType : std::uint8_t { Gunfire, Assault, Murder, CarTheft, HitAndRun, CopAssault, CopMurder, Explosion, Reckless };
	inline constexpr int kCrimeTypeCount = 9;

	enum class WeaponClass : std::uint8_t { None, Pistol, SMG, Shotgun, Rifle, Launcher, Thrown };
	enum class RideKind : std::uint8_t { None, CarSeat, Motorcycle, Helicopter, Boat, JetSki, Bicycle };
	enum class VehicleKind : std::uint8_t { Car, Motorcycle, Helicopter, Boat, JetSki, Bus, Truck, Bicycle };
	enum class Locomotion : std::uint8_t { OnFoot, InAir, Crouch, Swim, Seated, Ragdoll };

	struct VehicleCameraHints
	{
		float length = 0, width = 0, height = 0;
		Vec3 firstPersonLocal{};
		float chaseDistance = 0, chaseHeight = 0;
	};

	enum class VehicleClass : std::uint8_t { Compact, Sedan, Coupe, Muscle, Sport, Super, SUV, Pickup, Van, Police, Taxi };
	inline constexpr int kVehicleClassCount = 11;
	inline constexpr std::array<std::string_view, kVehicleClassCount> kVehicleClassNames = {
		"Compact", "Sedan", "Coupe", "Muscle", "Sport", "Super", "SUV", "Pickup", "Van", "Police", "Taxi" };

	struct CharacterStateData
	{

		Vec3 velocity{};
		Vec3 moveInputWorld{};
		float turnRate = 0.f;
		bool grounded = true;
		bool sprinting = false;
		bool crouching = false;
		Locomotion locomotion = Locomotion::OnFoot;
		float verticalSpeed = 0.f;
		bool isPlayer = false;
		bool dead = false;

		WeaponClass weapon = WeaponClass::None;
		bool aiming = false;
		float aimPitch = 0.f;
		float aimYawOffset = 0.f;
		Vec3 aimPoint{};
		bool hasLeftHandTarget = false; Vec3 leftHandTarget{};

		bool seated = false;
		float steer = 0.f;
		RideKind ride = RideKind::None;
		bool hasIkHandL = false, hasIkHandR = false, hasIkFootL = false, hasIkFootR = false;
		Vec3 ikHandL{}, ikHandR{}, ikFootL{}, ikFootR{};

		std::string_view activity{};

		bool trigJump = false, trigLand = false, trigFire = false, trigReload = false, trigHit = false, trigMelee = false, trigRoll = false,
			trigEnterVehicle = false, trigExitVehicle = false, trigThrow = false;

		float jumpWindupLeft = 0.f, jumpWindupTotal = 0.f;
		Vec3 lastHitDirection{};

		Vec3 lookTarget{};
	};

	struct HealthState
	{
		float max = 100.f;
		float current = 100.f;
		float armor = 0.f;
		bool invulnerable = false;
	};
	constexpr bool IsDead(const HealthState& h) { return h.current <= 0.f; }
	constexpr float Fraction(const HealthState& h) { return h.max > 0.f ? Clamp01(h.current / h.max) : 0.f; }

	struct DamageResult { bool applied = false; bool died = false; };

	constexpr DamageResult TakeDamage(HealthState& h, const DamageInfo& d)
	{
		if (IsDead(h) || h.invulnerable) { return {}; }
		float a = d.amount;
		if (h.armor > 0.f && (d.kind == DamageKind::Bullet || d.kind == DamageKind::Explosion))
		{
			const float ab = Min(h.armor, a * 0.8f);
			h.armor -= ab;
			a -= ab;
		}
		h.current = Max(0.f, h.current - a);
		return { true, h.current <= 0.f };
	}
	constexpr void Heal(HealthState& h, float amount) { if (!IsDead(h)) { h.current = Min(h.max, h.current + amount); } }
	constexpr void Revive(HealthState& h) { h.current = h.max; }
}

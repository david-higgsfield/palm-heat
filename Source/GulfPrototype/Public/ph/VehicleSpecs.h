#pragma once

#include "ph/Contracts.h"

namespace ph::vehicle
{
	enum class DriveLayout : std::uint8_t { RWD, FWD, AWD };

	struct Tuning
	{

		float defaultMass = 1500.f;
		float comHeight = 0.44f;
		float frontWeight = 0.53f;

		float rideFreqFront = 1.5f, rideFreqRear = 1.65f;
		float dampBump = 0.34f, dampRebound = 0.6f;
		float bump = 0.10f, droop = 0.12f;
		float antiRollFront = 0.45f, antiRollRear = 0.32f;

		float gripFront = 1.15f, gripRear = 1.20f;
		float longGrip = 1.3f;
		float slideGrip = 0.84f;
		float peakSlipDeg = 8.f;
		float loadSensitivity = 0.07f;
		float rollResist = 0.014f;

		float powerKW = 150.f;
		float topSpeedKmh = 200.f;
		float redline = 6500.f, idle = 850.f;
		int gearCount = 5;
		float firstGearTopKmh = 58.f;
		DriveLayout layout = DriveLayout::RWD;
		float awdFrontShare = 0.4f;
		float engineBrake = 1.3f;
		float shiftTime = 0.2f;
		float engineInertia = 0.22f;

		float brakeG = 1.05f;
		float brakeBiasFront = 0.62f;

		float maxSteerDeg = 36.f;
		float steerRateIn = 3.3f, steerRateOut = 6.5f;
		float counterSteer = 0.65f;
		float highSpeedSteer = 1.15f;

		float downforce = 0.45f;
		float tractionControl = 0.3f;
		float stability = 0.2f;

		float health = 1000.f;
		bool muscleSound = false;
		bool heavy = false;
	};

	constexpr Tuning TuningForClass(VehicleClass c)
	{
		Tuning t{};
		switch (c)
		{
		case VehicleClass::Compact:
			t.defaultMass = 1150.f; t.powerKW = 105.f; t.topSpeedKmh = 182.f; t.layout = DriveLayout::FWD; t.frontWeight = 0.6f;
			t.gripFront = 1.15f; t.gripRear = 1.16f; t.comHeight = 0.46f; t.rideFreqFront = 1.6f; t.rideFreqRear = 1.75f;
			t.gearCount = 5; t.firstGearTopKmh = 52.f; t.tractionControl = 0.35f; t.health = 800.f; t.redline = 6400.f; break;
		case VehicleClass::Sedan:
			t.defaultMass = 1550.f; t.powerKW = 170.f; t.topSpeedKmh = 212.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.53f;
			t.gripFront = 1.0f; t.gripRear = 1.05f; t.gearCount = 5; t.firstGearTopKmh = 60.f; break;
		case VehicleClass::Coupe:
			t.defaultMass = 1420.f; t.powerKW = 225.f; t.topSpeedKmh = 238.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.52f;
			t.gripFront = 1.22f; t.gripRear = 1.26f; t.rideFreqFront = 1.7f; t.rideFreqRear = 1.85f; t.gearCount = 6; t.firstGearTopKmh = 62.f;
			t.tractionControl = 0.2f; t.comHeight = 0.42f; t.redline = 7000.f; break;
		case VehicleClass::Muscle:
			t.defaultMass = 1720.f; t.powerKW = 370.f; t.topSpeedKmh = 255.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.55f;
			t.gripFront = 1.12f; t.gripRear = 1.17f; t.slideGrip = 0.86f; t.rideFreqFront = 1.4f; t.rideFreqRear = 1.55f;
			t.dampBump = 0.3f; t.dampRebound = 0.52f; t.bump = 0.115f; t.droop = 0.13f; t.antiRollFront = 0.4f; t.antiRollRear = 0.26f;
			t.gearCount = 5; t.firstGearTopKmh = 72.f; t.tractionControl = 0.22f; t.stability = 0.1f; t.counterSteer = 0.75f; t.longGrip = 1.25f;
			t.redline = 6200.f; t.idle = 800.f; t.engineBrake = 1.6f; t.muscleSound = true; t.health = 1100.f; break;
		case VehicleClass::Sport:
			t.defaultMass = 1480.f; t.powerKW = 330.f; t.topSpeedKmh = 275.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.5f;
			t.gripFront = 1.34f; t.gripRear = 1.4f; t.rideFreqFront = 1.85f; t.rideFreqRear = 2.0f; t.dampBump = 0.4f; t.dampRebound = 0.68f;
			t.bump = 0.09f; t.droop = 0.10f; t.antiRollFront = 0.6f; t.antiRollRear = 0.44f; t.comHeight = 0.4f; t.downforce = 0.8f; t.brakeG = 1.2f;
			t.gearCount = 6; t.firstGearTopKmh = 68.f; t.tractionControl = 0.15f; t.redline = 7400.f; t.shiftTime = 0.14f; break;
		case VehicleClass::Super:
			t.defaultMass = 1450.f; t.powerKW = 520.f; t.topSpeedKmh = 325.f; t.layout = DriveLayout::AWD; t.awdFrontShare = 0.28f; t.frontWeight = 0.44f;
			t.gripFront = 1.5f; t.gripRear = 1.58f; t.longGrip = 1.12f; t.rideFreqFront = 2.1f; t.rideFreqRear = 2.3f; t.dampBump = 0.45f; t.dampRebound = 0.72f;
			t.bump = 0.075f; t.droop = 0.085f; t.antiRollFront = 0.7f; t.antiRollRear = 0.52f; t.comHeight = 0.36f; t.downforce = 1.7f;
			t.gearCount = 6; t.firstGearTopKmh = 82.f; t.tractionControl = 0.25f; t.stability = 0.25f; t.redline = 8200.f; t.shiftTime = 0.09f;
			t.brakeG = 1.3f; t.peakSlipDeg = 7.f; t.health = 900.f; break;
		case VehicleClass::SUV:
			t.defaultMass = 2150.f; t.powerKW = 245.f; t.topSpeedKmh = 205.f; t.layout = DriveLayout::AWD; t.awdFrontShare = 0.45f; t.frontWeight = 0.54f;
			t.gripFront = 1.06f; t.gripRear = 1.1f; t.rideFreqFront = 1.35f; t.rideFreqRear = 1.5f; t.bump = 0.14f; t.droop = 0.16f;
			t.comHeight = 0.6f; t.antiRollFront = 0.7f; t.antiRollRear = 0.5f; t.gearCount = 5; t.firstGearTopKmh = 55.f; t.health = 1400.f;
			t.maxSteerDeg = 34.f; t.steerRateIn = 2.9f; t.redline = 6000.f; break;
		case VehicleClass::Pickup:
			t.defaultMass = 2300.f; t.powerKW = 260.f; t.topSpeedKmh = 190.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.57f;
			t.gripFront = 1.0f; t.gripRear = 1.02f; t.rideFreqFront = 1.4f; t.rideFreqRear = 1.6f; t.bump = 0.14f; t.droop = 0.16f;
			t.comHeight = 0.62f; t.antiRollFront = 0.65f; t.antiRollRear = 0.4f; t.gearCount = 5; t.firstGearTopKmh = 52.f; t.health = 1500.f;
			t.maxSteerDeg = 33.f; t.steerRateIn = 2.8f; t.tractionControl = 0.1f; t.redline = 5600.f; t.muscleSound = true; break;
		case VehicleClass::Van:
			t.defaultMass = 2400.f; t.powerKW = 155.f; t.topSpeedKmh = 165.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.52f;
			t.gripFront = 0.98f; t.gripRear = 1.0f; t.rideFreqFront = 1.35f; t.rideFreqRear = 1.55f; t.bump = 0.13f; t.droop = 0.15f;
			t.comHeight = 0.7f; t.antiRollFront = 0.75f; t.antiRollRear = 0.55f; t.gearCount = 4; t.firstGearTopKmh = 45.f; t.health = 1500.f;
			t.maxSteerDeg = 34.f; t.steerRateIn = 2.6f; t.brakeG = 0.95f; t.redline = 5200.f; break;
		case VehicleClass::Police:
			t.defaultMass = 1800.f; t.powerKW = 320.f; t.topSpeedKmh = 250.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.54f;
			t.gripFront = 1.2f; t.gripRear = 1.25f; t.rideFreqFront = 1.65f; t.rideFreqRear = 1.8f; t.gearCount = 5; t.firstGearTopKmh = 66.f;
			t.brakeG = 1.2f; t.health = 1500.f; t.tractionControl = 0.3f; t.comHeight = 0.45f; break;
		case VehicleClass::Taxi:
			t.defaultMass = 1650.f; t.powerKW = 150.f; t.topSpeedKmh = 195.f; t.layout = DriveLayout::RWD; t.frontWeight = 0.54f;
			t.gripFront = 1.1f; t.gripRear = 1.15f; t.gearCount = 5; t.firstGearTopKmh = 55.f; t.health = 1200.f; break;
		}
		return t;
	}

	constexpr Tuning HeavyTuning(float mass, float kw, float topKmh, float gripF, float gripR, float com, float health, float redline, float brakeG, float lockDeg)
	{
		Tuning t{};
		t.heavy = true;
		t.defaultMass = mass; t.powerKW = kw; t.topSpeedKmh = topKmh; t.layout = DriveLayout::RWD; t.frontWeight = 0.42f;
		t.gripFront = gripF; t.gripRear = gripR; t.longGrip = 1.15f; t.slideGrip = 0.82f; t.peakSlipDeg = 7.f; t.loadSensitivity = 0.04f; t.rollResist = 0.011f;
		t.comHeight = com; t.rideFreqFront = 1.25f; t.rideFreqRear = 1.4f; t.dampBump = 0.4f; t.dampRebound = 0.7f; t.bump = 0.13f; t.droop = 0.15f;
		t.antiRollFront = 0.9f; t.antiRollRear = 0.7f;
		t.redline = redline; t.idle = 620.f; t.gearCount = 5; t.firstGearTopKmh = mass > 9000.f ? 22.f : 30.f;
		t.engineBrake = 1.1f; t.shiftTime = 0.45f; t.engineInertia = 1.2f;
		t.brakeG = brakeG; t.brakeBiasFront = 0.5f;
		t.maxSteerDeg = lockDeg; t.steerRateIn = 1.7f; t.steerRateOut = 3.2f; t.counterSteer = 0.3f; t.highSpeedSteer = 1.05f;
		t.downforce = 0.f; t.tractionControl = 0.6f; t.stability = 0.5f;
		t.health = health; t.muscleSound = false;
		return t;
	}

	struct BodySpec
	{
		std::string_view name{};
		std::string_view displayName{};
		VehicleClass vehicleClass = VehicleClass::Sedan;
		VehicleKind kind = VehicleKind::Car;
		float length = 4.6f, width = 1.85f, height = 1.4f, wheelbase = 2.7f, trackFront = 1.55f, trackRear = 1.55f;
		float massKg = 1500.f;
		float wheelRadius = 0.34f, wheelWidth = 0.24f;
		bool showsDriver = false;

		bool hasWheelPositions = false;
		Vec3 wheelLocal[4] = {};

		bool hasCenterOfMass = false;
		Vec3 centerOfMassLocal{};
	};

	namespace detail
	{
		constexpr char LowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

		constexpr bool ContainsNoCase(std::string_view text, std::string_view part)
		{
			if (part.empty()) { return true; }
			if (text.size() < part.size()) { return false; }
			for (std::size_t i = 0; i + part.size() <= text.size(); i++)
			{
				bool same = true;
				for (std::size_t k = 0; k < part.size() && same; k++) { same = LowerAscii(text[i + k]) == part[k]; }
				if (same) { return true; }
			}
			return false;
		}
		constexpr bool NameHas(const BodySpec& v, std::string_view part) { return ContainsNoCase(v.name, part) || ContainsNoCase(v.displayName, part); }
	}

	constexpr Tuning TuningFor(const BodySpec& v)
	{
		if (v.kind == VehicleKind::Bus) { return HeavyTuning(11500.f, 230.f, 105.f, 0.86f, 0.9f, 1.0f, 4500.f, 2700.f, 0.72f, 44.f); }
		if (detail::NameHas(v, "swat")) { return HeavyTuning(6800.f, 320.f, 140.f, 0.76f, 0.8f, 0.92f, 6500.f, 3600.f, 0.85f, 38.f); }
		if (detail::NameHas(v, "ambulance")) { return HeavyTuning(4300.f, 240.f, 155.f, 0.78f, 0.82f, 0.85f, 2400.f, 4200.f, 0.9f, 38.f); }
		if (detail::NameHas(v, "fire")) { return HeavyTuning(13000.f, 330.f, 110.f, 0.66f, 0.7f, 1.05f, 6000.f, 2600.f, 0.72f, 40.f); }
		if (v.kind == VehicleKind::Truck) { return HeavyTuning(detail::NameHas(v, "garbage") ? 12000.f : 6500.f, 200.f, 120.f, 0.7f, 0.74f, 1.0f, 3200.f, 3200.f, 0.78f, 40.f); }
		Tuning t = TuningForClass(v.vehicleClass);
		if (v.vehicleClass == VehicleClass::Police && (detail::NameHas(v, "suv") || v.height > 1.68f))
		{

			t = TuningForClass(VehicleClass::SUV);
			t.powerKW = 330.f; t.topSpeedKmh = 225.f; t.gripFront = 1.18f; t.gripRear = 1.22f; t.brakeG = 1.15f; t.health = 1900.f; t.firstGearTopKmh = 60.f;
			t.layout = DriveLayout::AWD; t.tractionControl = 0.3f; t.comHeight = 0.56f;
		}
		return t;
	}

	struct TyreSurfaceInfo { float grip; float drag; std::string_view fx; };
	constexpr TyreSurfaceInfo TyreSurface(SurfaceType s)
	{
		switch (s)
		{
		case SurfaceType::Sand: return { 0.58f, 0.11f, "dust_puff" };
		case SurfaceType::Grass: return { 0.72f, 0.045f, "dust_puff" };
		case SurfaceType::Dirt: return { 0.7f, 0.05f, "dust_puff" };
		case SurfaceType::Wood: return { 0.93f, 0.004f, "tire_smoke" };
		case SurfaceType::Metal: return { 0.85f, 0.f, "tire_smoke" };
		case SurfaceType::Water: return { 0.5f, 0.2f, "water_splash" };
		case SurfaceType::Concrete: return { 0.98f, 0.f, "tire_smoke" };
		default: return { 1.f, 0.f, "tire_smoke" };
		}
	}
}

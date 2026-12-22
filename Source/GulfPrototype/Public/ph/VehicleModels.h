#pragma once

#include "ph/VehicleSpecs.h"

#include <array>

namespace ph::vehicle
{
	inline constexpr int kModelCount = 22;

	namespace detail
	{
		constexpr BodySpec Model(std::string_view name, std::string_view displayName, VehicleClass c, VehicleKind k, float length, float width, float height,
			float wheelbase, float trackFront, float trackRear, float massKg, float wheelRadius, float wheelWidth, bool showsDriver)
		{
			BodySpec s{};
			s.name = name; s.displayName = displayName; s.vehicleClass = c; s.kind = k; s.length = length; s.width = width; s.height = height;
			s.wheelbase = wheelbase; s.trackFront = trackFront; s.trackRear = trackRear; s.massKg = massKg; s.wheelRadius = wheelRadius; s.wheelWidth = wheelWidth;
			s.showsDriver = showsDriver;
			return s;
		}
	}

	inline constexpr std::array<BodySpec, kModelCount> Models = { {
		detail::Model("Brisa", "Brisa", VehicleClass::Sedan, VehicleKind::Car, 4.56f, 1.775f, 1.492f, 2.582f, 1.406f, 1.401f, 1320.0f, 0.3352f, 0.245f, true),
		detail::Model("Cabana", "Cabana", VehicleClass::Coupe, VehicleKind::Car, 5.3f, 1.963f, 1.445f, 2.999f, 1.621f, 1.622f, 1750.0f, 0.3485f, 0.255f, true),
		detail::Model("Drover", "Drover", VehicleClass::Pickup, VehicleKind::Car, 5.75f, 2.147f, 2.039f, 3.537f, 1.76f, 1.759f, 2500.0f, 0.4935f, 0.285f, true),
		detail::Model("GladesXL", "Glades XL", VehicleClass::SUV, VehicleKind::Car, 4.98f, 1.935f, 1.952f, 2.975f, 1.489f, 1.524f, 2350.0f, 0.419f, 0.275f, true),
		detail::Model("Meteora", "Meteora", VehicleClass::Super, VehicleKind::Car, 4.48f, 1.961f, 1.177f, 2.569f, 1.63f, 1.663f, 1420.0f, 0.3638f, 0.295f, true),
		detail::Model("Packhorse", "Packhorse", VehicleClass::Van, VehicleKind::Car, 5.45f, 2.146f, 2.156f, 3.428f, 1.827f, 1.827f, 2300.0f, 0.455f, 0.235f, true),
		detail::Model("PalmCab", "Palm Cab", VehicleClass::Taxi, VehicleKind::Car, 4.56f, 1.775f, 1.492f, 2.582f, 1.416f, 1.411f, 1350.0f, 0.3352f, 0.235f, true),
		detail::Model("Palmetto", "Palmetto", VehicleClass::Sedan, VehicleKind::Car, 4.55f, 1.715f, 1.457f, 2.562f, 1.394f, 1.383f, 1180.0f, 0.3377f, 0.245f, true),
		detail::Model("Pico", "Pico", VehicleClass::Compact, VehicleKind::Car, 4.02f, 1.907f, 1.682f, 2.629f, 1.612f, 1.601f, 1150.0f, 0.3823f, 0.205f, true),
		detail::Model("PoliceCruiser", "Police Cruiser", VehicleClass::Police, VehicleKind::Car, 5.05f, 1.812f, 1.616f, 2.888f, 1.499f, 1.499f, 1900.0f, 0.3775f, 0.245f, true),
		detail::Model("Ronin", "Ronin", VehicleClass::Sport, VehicleKind::Car, 4.5f, 1.939f, 1.307f, 2.409f, 1.586f, 1.593f, 1450.0f, 0.3485f, 0.265f, true),
		detail::Model("Scythe", "Scythe", VehicleClass::Super, VehicleKind::Car, 4.66f, 2.001f, 1.205f, 2.639f, 1.651f, 1.681f, 1280.0f, 0.36f, 0.295f, true),
		detail::Model("ThresherGT", "Thresher GT", VehicleClass::Muscle, VehicleKind::Car, 4.92f, 1.943f, 1.353f, 2.835f, 1.629f, 1.639f, 1620.0f, 0.3598f, 0.275f, true),
		detail::Model("VantaGT", "Vanta GT", VehicleClass::Sport, VehicleKind::Car, 4.88f, 1.902f, 1.383f, 2.829f, 1.639f, 1.639f, 1700.0f, 0.3713f, 0.265f, true),
		detail::Model("Vespera", "Vespera", VehicleClass::Super, VehicleKind::Car, 4.4f, 1.93f, 1.086f, 2.494f, 1.528f, 1.633f, 1480.0f, 0.3322f, 0.295f, true),
		detail::Model("Ambulance", "Island Rescue Ambulance", VehicleClass::Van, VehicleKind::Truck, 6.4f, 2.45f, 2.75f, 3.762f, 1.733f, 1.842f, 4500.0f, 0.4118f, 0.26f, true),
		detail::Model("BoxTruck", "Flamingo Freight Box Truck", VehicleClass::Van, VehicleKind::Truck, 7.6f, 2.45f, 3.5f, 4.684f, 2.005f, 1.868f, 6000.0f, 0.5312f, 0.315f, true),
		detail::Model("FireEngine", "Island Fire Rescue Engine", VehicleClass::Van, VehicleKind::Truck, 9.0f, 2.5f, 3.05f, 4.609f, 1.984f, 1.855f, 14000.0f, 0.58f, 0.345f, true),
		detail::Model("GarbageTruck", "Island Sanitation Truck", VehicleClass::Van, VehicleKind::Truck, 7.4f, 2.5f, 3.2f, 3.766f, 2.024f, 1.885f, 9000.0f, 0.508f, 0.314f, true),
		detail::Model("IslandBus", "Island Transit Bus", VehicleClass::Van, VehicleKind::Bus, 10.6f, 2.55f, 3.05f, 4.784f, 2.144f, 1.851f, 11000.0f, 0.5f, 0.322f, true),
		detail::Model("PoliceSUV", "Police SUV", VehicleClass::Police, VehicleKind::Car, 5.38f, 2.06f, 1.93f, 3.01f, 1.714f, 1.715f, 2400.0f, 0.467f, 0.275f, true),
		detail::Model("SwatTruck", "Police SWAT Truck", VehicleClass::Police, VehicleKind::Truck, 6.0f, 2.45f, 2.65f, 3.211f, 2.006f, 2.004f, 5500.0f, 0.567f, 0.357f, true),
	} };

	constexpr const BodySpec* FindModel(std::string_view name)
	{
		for (const BodySpec& m : Models) { if (m.name == name) { return &m; } }
		return nullptr;
	}
}

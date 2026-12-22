#pragma once

#include "ph/MiamiMap.h"

#include <cmath>

namespace PHPedMap
{
	using namespace ph::map;

	inline constexpr float kNsX[3] = { BayRoadX, CollinsX, OceanDriveX };
	inline constexpr float kNsHalf[3] = { BayRoadHalf, CollinsHalf, OceanDriveHalf };

	inline bool IsCarriageway(float x, float z)
	{
		if (z > NSStreetZ0 && z < NSStreetZ1) { for (int i = 0; i < 3; ++i) { if (std::fabs(x - kNsX[i]) < kNsHalf[i]) { return true; } } }
		if (x > CrossX0 && x < CrossX1) { for (float zc : EWStreetZ) { if (std::fabs(z - zc) < CrossHalf) { return true; } } }
		return false;
	}

	inline int CrossAxis(float x, float z)
	{
		int axis = 0;
		if (z > NSStreetZ0 && z < NSStreetZ1) { for (int i = 0; i < 3; ++i) { if (std::fabs(x - kNsX[i]) < kNsHalf[i]) { axis |= 1; } } }
		if (x > CrossX0 && x < CrossX1) { for (float zc : EWStreetZ) { if (std::fabs(z - zc) < CrossHalf) { axis |= 2; } } }
		return axis;
	}

	inline bool NearHelipad(float x, float z)
	{
		const float dx = x - Helipad.x, dz = z - Helipad.z;
		return dx * dx + dz * dz < 11.f * 11.f;
	}

	inline float GroundY(float x, float z)
	{
		if (x > PierX0 && std::fabs(z - PierZ) <= PierHalfWidth + 0.5f) { return PierDeckY; }
		if (PierHead.Contains(x, z)) { return PierDeckY; }
		if (x < BayWallX) { return MarinaDeckY; }
		if (x > ParkX0 || std::fabs(z) > TipInnerZ) { return TerrainHeight(x, z); }
		return IsCarriageway(x, z) ? StreetY : SidewalkY;
	}

	inline bool OnStreetGrid(float x, float z) { return x >= BayWallX && x <= ParkX0 && std::fabs(z) <= TipInnerZ; }

	inline float WalkTop(float x, float z, float y)
	{
		if (OnStreetGrid(x, z)) { return y + 0.7f; }
		if (x > ParkX0 - 1.f && x < PierX0 + 10.f && std::fabs(z - PierZ) < 24.f) { return PierDeckY + 0.3f; }
		return y + 1.6f;
	}

	inline float PromenadeX(float z) { return 33.f + 1.8f * std::sin(z * 0.032f + 0.4f) + 0.5f * std::sin(z * 0.011f + 1.7f); }
	inline constexpr float kPromHalf = 2.f, kParkZ0 = -196.f, kParkZ1 = 128.f, kParkWallX = 45.f;
	inline constexpr float kSpurZ[4] = { -150.f, -75.f, 0.f, 75.f };
	inline constexpr float kGapZ[7] = { -175.f, -135.f, -90.f, -45.f, 0.f, 45.f, 90.f };
	inline constexpr float kPadZ[3] = { 5.4f, -80.f, 96.f };

	inline int ParkStrip(float x, float z)
	{
		if (z < kParkZ0 || z > kParkZ1 || x < OceanDriveX + OceanDriveHalf) { return -1; }
		if (x <= ParkX0 + 0.4f) { return 0; }
		const float px = PromenadeX(z);
		if (x < px - kPromHalf - 0.2f) { return 1; }
		if (x <= px + kPromHalf + 0.2f) { return 2; }
		return x < kParkWallX + 0.5f ? 3 : 4;
	}

	inline bool OnLawn(float x, float z)
	{
		const int s = ParkStrip(x, z);
		if (s == 1)
		{
			for (float sz : kSpurZ) { if (std::fabs(z - sz) < 1.7f) { return false; } }
			if (x < 12.8f) { for (float pz : kPadZ) { if (std::fabs(z - pz) < 2.1f) { return false; } } }
			return true;
		}
		if (s == 3)
		{
			for (float gz : kGapZ) { if (std::fabs(z - gz) < 1.9f) { return false; } }
			return true;
		}
		return false;
	}

	struct FZone
	{
		float X0, Z0, X1, Z1;
		float Weight;
		const char* Name;
		bool bJog, bBeach, bLeisure;
		float Swim;
		bool Contains(float x, float z) const { return x >= X0 && x <= X1 && z >= Z0 && z <= Z1; }
	};

	inline constexpr int kMaxZones = 48;

	inline int BuildZones(FZone* Out)
	{
		int n = 0;
		auto sv = [](std::string_view a, const char* b) { return a == std::string_view(b); };
		for (const Zone& z : PedZones)
		{
			const bool beach = z.name.substr(0, 5) == "beach";
			const bool pier = z.name.substr(0, 4) == "pier";
			FZone f{};
			f.X0 = z.rect.xMin(); f.Z0 = z.rect.yMin(); f.X1 = z.rect.xMax(); f.Z1 = z.rect.yMax();
			f.Weight = z.weight;
			f.Name = z.name.data();
			f.bBeach = beach;
			f.bJog = sv(z.name, "promenade") || beach || sv(z.name, "baywalk") || sv(z.name, "south_park");
			f.bLeisure = beach || sv(z.name, "promenade") || sv(z.name, "park") || pier || sv(z.name, "south_park");
			f.Swim = beach ? 0.8f : (sv(z.name, "promenade") || pier) ? 0.3f : (sv(z.name, "park") || sv(z.name, "south_park")) ? 0.18f : sv(z.name, "ocean_e_sidewalk") ? 0.12f : 0.f;
			Out[n++] = f;
		}
		const float bz0[2] = { BlockZ0, EndBlockZ0 }, bz1[2] = { BlockZ1, EndBlockZ1 };
		for (int b = 0; b < 2; ++b)
		{
			for (float s : { -1.f, 1.f })
			{
				const float z0 = s > 0 ? bz0[b] : -bz1[b], z1 = s > 0 ? bz1[b] : -bz0[b];
				Out[n++] = FZone{ AlleyX0 + 0.6f, z0, AlleyX1 - 0.6f, z1, b == 0 ? 0.3f : 0.1f, "alley", false, false, false, 0.f };
			}
		}
		for (int e = 0; e < 5; ++e)
		{
			const float zc = EWStreetZ[e], a = CrossHalf + 0.5f, c = CrossHalf + CrossSidewalk - 0.3f;
			const float w = (e == 0 || e == 4) ? 0.3f : 0.5f;
			for (float s : { -1.f, 1.f })
			{
				const float z0 = s > 0 ? zc + a : zc - c, z1 = s > 0 ? zc + c : zc - a;
				Out[n++] = FZone{ CollinsSidewalkEastX1, z0, OceanSidewalkWestX0, z1, w, "cross", false, false, false, 0.f };
				Out[n++] = FZone{ BayRoadSidewalkEastX1, z0, CollinsSidewalkWestX0, z1, w * 0.6f, "cross_w", false, false, false, 0.f };
			}
		}
		Out[n++] = FZone{ BayRoadX + BayRoadHalf + 0.5f, -185.f, BayRoadSidewalkEastX1 - 0.5f, 185.f, 0.6f, "bayroad_e", false, false, false, 0.f };
		Out[n++] = FZone{ PierHead.xMin() + 2.f, PierHead.yMin() + 2.f, PierHead.xMax() - 2.f, PierHead.yMax() - 2.f, 3.5f, "pier_head", false, false, true, 0.3f };
		return n;
	}

	inline float PaceOf(const char* Name)
	{
		unsigned int h = 2166136261u;
		for (const char* c = Name; *c; ++c) { h ^= static_cast<unsigned char>(*c); h *= 16777619u; }
		return 1.22f + 0.33f * ((h % 1000u) / 1000.f);
	}
}

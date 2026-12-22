#pragma once

#include "ph/Contracts.h"

#include <array>
#include <initializer_list>

namespace ph::map
{
	inline constexpr int Version = 2;

	inline constexpr float StreetY = 0.f, SidewalkY = 0.15f, CurbHeight = 0.15f, SeaLevel = -1.0f, PierDeckY = 2.4f;

	inline constexpr float OceanDriveX = 0.f, OceanDriveHalf = 5.5f;
	inline constexpr float OceanLaneOffset = 1.55f, OceanParkOffset = 4.3f;
	inline constexpr float OceanSidewalkWestX0 = -10.f, OceanSidewalkEastX1 = 9.f;
	inline constexpr float CollinsX = -101.f, CollinsHalf = 5.75f;
	inline constexpr float CollinsLaneOffset = 1.65f, CollinsParkOffset = 4.5f;
	inline constexpr float CollinsSidewalkWestX0 = -110.25f, CollinsSidewalkEastX1 = -92.25f;
	inline constexpr float BayRoadX = -160.f, BayRoadHalf = 4.f;
	inline constexpr float BayRoadLaneOffset = 1.7f;
	inline constexpr float BayRoadSidewalkEastX1 = -150.f;
	inline constexpr float BayWallX = -176.f;
	inline constexpr float NSStreetZ0 = -196.f, NSStreetZ1 = 196.f;

	inline constexpr std::array<float, 3> CrossZ = { -150.f, 0.f, 150.f };
	inline constexpr std::array<std::string_view, 3> CrossNames = { "3RD STREET", "PALM STREET", "PIER AVENUE" };
	inline constexpr std::array<float, 2> EndZ = { -192.f, 192.f };
	inline constexpr std::array<std::string_view, 2> EndNames = { "SOUTH POINTE DRIVE", "INLET BOULEVARD" };

	inline constexpr std::array<float, 5> EWStreetZ = { -192.f, -150.f, 0.f, 150.f, 192.f };
	inline constexpr std::array<std::string_view, 5> EWStreetNames = { "SOUTH POINTE DRIVE", "3RD STREET", "PALM STREET", "PIER AVENUE", "INLET BOULEVARD" };
	inline constexpr float CrossHalf = 4.f;
	inline constexpr float CrossLaneOffset = 1.7f, CrossSidewalk = 3.f;
	inline constexpr float CrossX0 = -164.f, CrossX1 = OceanDriveHalf;

	inline constexpr float BlockZ0 = 7.f, BlockZ1 = 143.f;
	inline constexpr float EndBlockZ0 = 157.f, EndBlockZ1 = 185.f;
	inline constexpr float AlleyX0 = -52.f, AlleyX1 = -47.f;
	inline constexpr float OceanLotsX0 = -47.f, OceanLotsX1 = -10.f;
	inline constexpr float BackLotsX0 = -92.25f, BackLotsX1 = -52.f;
	inline constexpr float WestLotsX0 = -150.f, WestLotsX1 = -110.25f;

	inline constexpr float ParkX0 = 9.f, ParkX1 = 45.f;
	inline constexpr float DuneX0 = 45.f, DuneX1 = 60.f;
	inline constexpr float BeachX0 = 60.f, WaterlineX = 130.f;
	inline constexpr float PierZ = 150.f, PierHalfWidth = 6.f, PierX0 = 45.f, PierX1 = 250.f;
	inline constexpr Rect PierPlaza = Rect::MinMax(9.f, 132.f, 45.f, 168.f);
	inline constexpr Rect PierHead = Rect::MinMax(205.f, 128.f, 250.f, 172.f);
	inline constexpr Vec3 FerrisWheelBase{ 228.f, PierDeckY, 150.f };
	inline constexpr float TipInnerZ = 199.f;
	inline constexpr float TipZ = 240.f;

	inline constexpr Rect SouthPark = Rect::MinMax(-176.f, -240.f, 60.f, -199.f);

	inline constexpr Rect NorthTip = Rect::MinMax(-176.f, 199.f, 60.f, 240.f);
	inline constexpr Vec3 Helipad{ -30.f, 0.25f, 221.f };
	inline constexpr Vec3 Lighthouse{ 40.f, 0.2f, -228.f };

	inline constexpr float MarinaDockZ = 214.f, MarinaDockX0 = -236.f, MarinaDockX1 = -176.f, MarinaDeckY = 0.6f;

	inline constexpr float MainlandX = -760.f;

	inline constexpr Rect PlayBounds = Rect::MinMax(-470.f, -520.f, 620.f, 520.f);
	inline constexpr float FlightCeiling = 320.f;
	inline constexpr Rect MinimapRect = Rect::MinMax(-290.f, -290.f, 290.f, 290.f);
	inline constexpr Vec3 PlayerStart{ -7.6f, SidewalkY, 22.f };
	inline constexpr float PlayerStartYaw = 20.f;

	inline constexpr std::array<std::string_view, 1> CarsOnHold = { "Scythe" };

	inline constexpr std::array<std::string_view, 3> HeroCarPreference = { "Ronin", "Meteora", "Scythe" };
	inline constexpr Vec3 HeroCarStart{ -OceanParkOffset, 0.f, 31.f };
	inline constexpr float HeroCarYaw = 180.f;
	inline constexpr Vec3 Hospital{ -96.f, SidewalkY, -171.f };
	inline constexpr Vec3 PoliceStation{ -96.f, SidewalkY, 171.f };

	static_assert(kPlayerStart.x == PlayerStart.x && kPlayerStart.y == PlayerStart.y && kPlayerStart.z == PlayerStart.z && kPlayerStartYaw == PlayerStartYaw);
	static_assert(kHeroCarStart.x == HeroCarStart.x && kHeroCarStart.y == HeroCarStart.y && kHeroCarStart.z == HeroCarStart.z && kHeroCarStartYaw == HeroCarYaw);

	constexpr bool IsCarOnHold(std::string_view model)
	{
		for (std::string_view n : CarsOnHold) { if (n == model) { return true; } }
		return false;
	}

	inline constexpr float CornerR = 38.f;

	inline float WaterlineXAt(float z)
	{
		float x = WaterlineX + 6.5f * Sin((z + 40.f) / 61.f) + 2.2f * Sin((z - 15.f) / 23.f) + 0.9f * Sin(z / 9.5f + 0.7f);
		const float dp = z - PierZ;
		x += 7.f * Exp(-dp * dp / (2.f * 34.f * 34.f));
		const float d = TipZ - Abs(z);
		if (d < CornerR)
		{
			const float u = 1.f - Clamp01(d / CornerR);
			x -= CornerR * (1.f - Sqrt(Clamp01(1.f - u * u)));
		}
		return x;
	}

	inline bool IsLand(float x, float z) { return x >= BayWallX && x <= WaterlineXAt(z) && Abs(z) <= TipZ; }

	inline float TerrainHeight(float x, float z)
	{
		float h;
		if (x < BayWallX) { return Max(-6.f, SeaLevel - 2.2f - (BayWallX - x) * 0.03f); }
		if (PierPlaza.Contains(x, z)) { return SidewalkY; }
		const float wx = WaterlineXAt(z);
		if (x <= ParkX0) { h = SidewalkY; }
		else if (x <= ParkX1) { h = SidewalkY + 0.05f + 0.12f * Sin(x * 0.21f + z * 0.045f) * SmoothStep(0.f, 1.f, (x - ParkX0) / 6.f); }
		else if (x <= DuneX1)
		{
			const float t = (x - DuneX0) / (DuneX1 - DuneX0);
			const float ridge = Sin(t * kPi);
			h = SidewalkY + 0.1f + ridge * (0.95f + 0.3f * Sin(z * 0.11f) + 0.15f * Sin(z * 0.37f + 1.3f)) + Lerp(0.f, 0.45f, t);
		}
		else if (x <= wx)
		{
			const float t = (x - BeachX0) / (wx - BeachX0);
			h = Lerp(0.7f, SeaLevel, t * t * (3.f - 2.f * t) * 0.35f + t * 0.65f) + 0.05f * Sin(x * 0.5f + z * 0.13f) * (1.f - t);
		}
		else { h = Max(-7.f, SeaLevel - (x - wx) * 0.075f); }

		const float over = Abs(z) - TipZ;
		if (over > 0.f) { h = Min(h, Lerp(Min(h, 0.6f), -5.f, Clamp01(over / 9.f))); }
		return h;
	}

	struct Spot { Vec3 pos; float yaw; std::string_view tag; };

	inline constexpr std::array<Spot, 6> BikeSpots = { {
		{ { -4.7f, 0.f, 14.5f }, 250.f, "start" },
		{ { -4.7f, 0.f, -52.f }, 250.f, "ocean" },
		{ { -96.4f, 0.f, 72.f }, 110.f, "taqueria" },
		{ { -96.4f, 0.f, -95.f }, 110.f, "pawn" },
		{ { 22.f, 0.15f, 140.f }, 0.f, "pier_plaza" },
		{ { -120.f, 0.15f, 206.f }, 90.f, "marina" },
	} };

	inline constexpr std::array<Spot, 5> BoatSpots = { {
		{ { -190.f, SeaLevel, 221.f }, 0.f, "speedboat" },
		{ { -200.f, SeaLevel, 207.f }, 180.f, "speedboat" },
		{ { -210.f, SeaLevel, 221.f }, 0.f, "boat" },
		{ { -220.f, SeaLevel, 207.f }, 180.f, "boat" },
		{ { -230.f, SeaLevel, 221.f }, 0.f, "yacht" },
	} };

	inline std::array<Spot, 3> JetSkiSpots()
	{
		return { {
			{ { WaterlineXAt(-28.f) + 2.2f, SeaLevel, -28.f }, 90.f, "jetski" },
			{ { WaterlineXAt(24.f) + 2.2f, SeaLevel, 24.f }, 90.f, "jetski" },
			{ { -181.f, SeaLevel, 196.f }, 270.f, "jetski" },
		} };
	}

	enum class LotKind : std::uint8_t { Hotel, Shop, Motel, GasStation, Garage, Condo, Outskirt, Plaza, Civic, Park };
	enum class Facing : std::uint8_t { East, West, North, South };

	struct Lot
	{
		char idText[12] = {};
		std::uint8_t idLength = 0;
		LotKind kind = LotKind::Hotel;
		Facing facing = Facing::East;
		float x0 = 0, z0 = 0, x1 = 0, z1 = 0;
		std::string_view theme{};
		std::string_view themeSuffix{};
		int floors = 0;
		bool corner = false;

		constexpr std::string_view id() const { return { idText, idLength }; }
		constexpr Vec3 Center() const { return { (x0 + x1) * 0.5f, 0.f, (z0 + z1) * 0.5f }; }
		constexpr float Width() const { return (facing == Facing::East || facing == Facing::West) ? z1 - z0 : x1 - x0; }
		constexpr float Depth() const { return (facing == Facing::East || facing == Facing::West) ? x1 - x0 : z1 - z0; }
	};

	inline constexpr int LotCount = 33;

	namespace detail
	{
		constexpr void SetId(Lot& l, std::string_view text)
		{
			l.idLength = 0;
			for (char c : text) { if (l.idLength < 11) { l.idText[l.idLength++] = c; } }
		}
		constexpr void SetBlockId(Lot& l, std::string_view prefix, bool north, int oneBased)
		{
			SetId(l, prefix);
			l.idText[l.idLength++] = north ? 'N' : 'S';
			l.idText[l.idLength++] = static_cast<char>('0' + oneBased);
		}
		constexpr bool Has(std::string_view text, std::string_view part) { return text.find(part) != std::string_view::npos; }

		constexpr std::array<Lot, LotCount> BuildLots()
		{
			std::array<Lot, LotCount> lots{};
			int n = 0;

			constexpr float five[6] = { 7.f, 34.f, 61.f, 88.f, 115.f, 143.f };
			constexpr float three[4] = { 7.f, 52.f, 97.f, 143.f };
			constexpr std::string_view odN[5] = {
				"THE SOLSTICE \xE2\x80\x94 8 floors (tall deco hotel with setbacks), peach + white, corner fin tower with vertical neon",
				"PARADISO \xE2\x80\x94 3 floors, lavender + white, porthole windows",
				"THE TIDELINE \xE2\x80\x94 4 floors, aqua + cream, long eyebrows, glass block",
				"SUNDIAL HOTEL \xE2\x80\x94 3 floors, cream + orange stripes, stepped parapet",
				"PIER HOUSE \xE2\x80\x94 2 floors bar / restaurant + arcade, white + red, roof terrace" };
			constexpr std::string_view odS[5] = {
				"HOTEL AZUL \xE2\x80\x94 6 floors, white + cobalt, rounded corner, rooftop sign",
				"THE CORALINE \xE2\x80\x94 9 floors (tall deco hotel with a stepped crown), white + turquoise, symmetric tripartite facade",
				"LUNA MAR \xE2\x80\x94 3 floors, butter yellow + white, curved balconies",
				"THE SEAGRAPE \xE2\x80\x94 4 floors, coral pink + mint trims",
				"HOTEL VERANO \xE2\x80\x94 3 floors, mint + white, nautical railings" };
			constexpr std::string_view ceN[5] = {
				"ISLAND MART convenience store + flats, 2 floors",
				"SUDS coin laundry + INK HARBOR tattoo, 2 floors",
				"COLLINS PARKING \xE2\x80\x94 open-deck garage, 4 levels",
				"EL GALLO taqueria + DISCO VINYL records, 2 floors",
				"SUNSHINE MOTEL \xE2\x80\x94 2 floors, U-shape around a parking court, big roadside sign" };
			constexpr std::string_view ceS[5] = {
				"ZIPGAS gas station \xE2\x80\x94 canopy, 4 pumps, kiosk (corner lot, mostly open)",
				"BODEGA LA PALMA + pharmacy, 3 floors of flats above",
				"PAWN & AMMO DEPOT, barred windows, 2 floors",
				"SURF SHACK + smoothie bar, 2 floors, mural side wall",
				"DELUXE apartments, 4 floors, exterior walkways" };

			constexpr std::string_view cwN[3] = {
				"MERIDIAN TOWER \xE2\x80\x94 26-floor residential tower: white concrete + sea-blue glass, wrap-around curved balconies, pool deck on a 3-level parking podium, shops at street level",
				"THE ATLANTICA \xE2\x80\x94 34 floors: slender glass tower with a sail-shaped crown, glass balustrades, double-height lobby",
				"BAYVIEW RESIDENCES \xE2\x80\x94 42 floors: stepped tower with corner terraces, rooftop pool and lit crown" };
			constexpr std::string_view cwS[3] = {
				"PALM COURT \xE2\x80\x94 22 floors: pink + white post-modern condo, arched crown, deep balconies",
				"ONE COLLINS \xE2\x80\x94 46 floors, the tallest: twin towers on one podium, dark glass + white fins, sky bridge, lit crown",
				"CASA DEL SOL \xE2\x80\x94 30 floors: terracotta + cream Mediterranean tower, loggias, tiled pyramid crown" };
			constexpr int odNf[5] = { 8, 3, 4, 3, 2 }, odSf[5] = { 6, 9, 3, 4, 3 }, ceNf[5] = { 2, 2, 4, 2, 2 }, ceSf[5] = { 1, 4, 2, 2, 4 };
			constexpr int cwNf[3] = { 26, 34, 42 }, cwSf[3] = { 22, 46, 30 };
			for (int s = 0; s < 2; s++)
			{
				const bool north = s == 0;
				for (int i = 0; i < 5; i++)
				{
					float a = five[i], b = five[i + 1];
					if (!north) { const float t = a; a = -b; b = -t; }
					Lot& od = lots[n++];
					SetBlockId(od, "OD_", north, i + 1);
					od.kind = LotKind::Hotel; od.facing = Facing::East; od.x0 = OceanLotsX0; od.x1 = OceanLotsX1; od.z0 = a; od.z1 = b;
					od.theme = (north ? odN : odS)[i]; od.floors = (north ? odNf : odSf)[i]; od.corner = i == 0 || i == 4;
					LotKind k = LotKind::Shop;
					const std::string_view th = (north ? ceN : ceS)[i];
					if (Has(th, "MOTEL")) { k = LotKind::Motel; }
					else if (Has(th, "gas station")) { k = LotKind::GasStation; }
					else if (Has(th, "garage")) { k = LotKind::Garage; }
					Lot& ce = lots[n++];
					SetBlockId(ce, "CE_", north, i + 1);
					ce.kind = k; ce.facing = Facing::West; ce.x0 = BackLotsX0; ce.x1 = BackLotsX1; ce.z0 = a; ce.z1 = b;
					ce.theme = th; ce.floors = (north ? ceNf : ceSf)[i]; ce.corner = i == 0 || i == 4;
				}
				for (int i = 0; i < 3; i++)
				{
					float a = three[i], b = three[i + 1];
					if (!north) { const float t = a; a = -b; b = -t; }
					Lot& cw = lots[n++];
					SetBlockId(cw, "CW_", north, i + 1);
					cw.kind = LotKind::Condo; cw.facing = Facing::East; cw.x0 = WestLotsX0; cw.x1 = WestLotsX1; cw.z0 = a; cw.z1 = b;
					cw.theme = (north ? cwN : cwS)[i]; cw.themeSuffix = " (finished rear onto Bay Road: garage entrance, service doors)";
					cw.floors = (north ? cwNf : cwSf)[i]; cw.corner = i == 0 || i == 2;
				}
			}

			const float n0 = EndBlockZ0, n1 = EndBlockZ1;
			{
				Lot& l = lots[n++]; SetId(l, "NE_POLICE"); l.kind = LotKind::Civic; l.facing = Facing::West; l.x0 = BackLotsX0; l.x1 = BackLotsX1; l.z0 = n0; l.z1 = n1; l.floors = 2; l.corner = true;
				l.theme = "POLICE STATION \xE2\x80\x94 2 floors, sand-coloured stucco + blue trim, glass entrance, garage bay with roll doors, flagpoles, antenna mast, the word POLICE only";
			}
			{
				Lot& l = lots[n++]; SetId(l, "NE_MARINA"); l.kind = LotKind::Civic; l.facing = Facing::East; l.x0 = WestLotsX0; l.x1 = WestLotsX1; l.z0 = n0; l.z1 = n1; l.floors = 2; l.corner = true;
				l.theme = "HARBOR HOUSE \xE2\x80\x94 marina office + yacht club bar, 2 floors, white clapboard + navy, wrap-around deck, nautical flags";
			}
			{
				Lot& l = lots[n++]; SetId(l, "NE_PIERLOT"); l.kind = LotKind::Plaza; l.facing = Facing::East; l.x0 = OceanLotsX0; l.x1 = OceanLotsX1; l.z0 = n0; l.z1 = n1; l.floors = 0; l.corner = true;
				l.theme = "open parking lot for the pier: asphalt, painted bays, pay booth, bike + scooter rental rack (no building)";
			}
			{
				Lot& l = lots[n++]; SetId(l, "SE_CLINIC"); l.kind = LotKind::Civic; l.facing = Facing::West; l.x0 = BackLotsX0; l.x1 = BackLotsX1; l.z0 = -n1; l.z1 = -n0; l.floors = 2; l.corner = true;
				l.theme = "SOUTH BEACH URGENT CARE \xE2\x80\x94 clinic, 2 floors, white + teal, covered ambulance bay, red-cross-free generic medical sign (blue H / heart-beat line)";
			}
			{
				Lot& l = lots[n++]; SetId(l, "SE_COURTS"); l.kind = LotKind::Plaza; l.facing = Facing::East; l.x0 = WestLotsX0; l.x1 = WestLotsX1; l.z0 = -n1; l.z1 = -n0; l.floors = 0; l.corner = true;
				l.theme = "public courts: one basketball court + one tennis court, chain-link fence, bleachers, drinking fountain (no building)";
			}
			{
				Lot& l = lots[n++]; SetId(l, "SE_PARKGATE"); l.kind = LotKind::Park; l.facing = Facing::East; l.x0 = OceanLotsX0; l.x1 = OceanLotsX1; l.z0 = -n1; l.z1 = -n0; l.floors = 0; l.corner = true;
				l.theme = "South Pointe Park gate: lawn, palms, a fountain, benches (no building)";
			}
			{
				Lot& l = lots[n++]; SetId(l, "PIER_PLAZA"); l.kind = LotKind::Plaza; l.facing = Facing::West; l.x0 = PierPlaza.xMin(); l.x1 = PierPlaza.xMax(); l.z0 = PierPlaza.yMin(); l.z1 = PierPlaza.yMax();
				l.theme = "pier entrance plaza: arch sign SUNSET PIER, ticket booth, kiosks"; l.floors = 1;
			}
			return lots;
		}
	}

	inline constexpr std::array<Lot, LotCount> Lots = detail::BuildLots();

	constexpr const Lot* FindLot(std::string_view lotId)
	{
		for (const Lot& l : Lots) { if (l.id() == lotId) { return &l; } }
		return nullptr;
	}

	inline constexpr std::array<float, 3> NSStreetX = { BayRoadX, CollinsX, OceanDriveX };
	inline constexpr std::array<std::string_view, 3> NSStreetNames = { "BAY ROAD", "COLLINS AVENUE", "OCEAN DRIVE" };
	inline constexpr std::array<float, 3> NSLaneOff = { BayRoadLaneOffset, CollinsLaneOffset, OceanLaneOffset };
	inline constexpr std::array<float, 3> NSSpeedKmh = { 35.f, 50.f, 40.f };
	inline constexpr float EWSpeedKmh = 35.f;
	inline constexpr float JunctionGap = 10.5f;

	inline constexpr int JunctionCount = 15;

	inline constexpr std::array<Vec3, JunctionCount> Junctions = [] {
		std::array<Vec3, JunctionCount> j{};
		int n = 0;
		for (float x : NSStreetX) { for (float z : EWStreetZ) { j[n++] = { x, 0.f, z }; } }
		return j;
	}();

	constexpr Vec3 JunctionCentre(Vec3 p)
	{
		float bx = NSStreetX[0], bz = EWStreetZ[0];
		for (float x : NSStreetX) { if (Abs(p.x - x) < Abs(p.x - bx)) { bx = x; } }
		for (float z : EWStreetZ) { if (Abs(p.z - z) < Abs(p.z - bz)) { bz = z; } }
		return { bx, 0.f, bz };
	}

	inline constexpr std::array<Vec3, 3> SignalJunctions = { { { CollinsX, 0.f, 0.f }, { OceanDriveX, 0.f, 0.f }, { CollinsX, 0.f, 150.f } } };

	inline constexpr int LaneCount = 44;
	inline constexpr int LaneMaxNext = 4;

	struct Lane
	{
		int id = 0;
		Vec3 a{}, b{};
		std::string_view street{};
		float speedLimit = 0.f;
		bool entry = false, exit = false;
		std::array<int, LaneMaxNext> next{};
		int nextCount = 0;

		Vec3 Dir() const { return Normalized(b - a); }
		float Length() const { return Distance(a, b); }
	};

	namespace detail
	{
		inline std::array<Lane, LaneCount> BuildLanes()
		{
			std::array<Lane, LaneCount> lanes{};
			int n = 0;
			auto add = [&lanes, &n](Vec3 a, Vec3 b, std::string_view street, float kmh)
			{
				Lane& l = lanes[static_cast<std::size_t>(n)];
				l.id = n; l.a = a; l.b = b; l.street = street; l.speedLimit = kmh / 3.6f;
				n++;
			};

			for (std::size_t s = 0; s < NSStreetX.size(); s++)
			{
				for (std::size_t i = 0; i + 1 < EWStreetZ.size(); i++)
				{
					const float z0 = EWStreetZ[i] + JunctionGap, z1 = EWStreetZ[i + 1] - JunctionGap, cx = NSStreetX[s], off = NSLaneOff[s];
					add({ cx + off, 0.f, z0 }, { cx + off, 0.f, z1 }, NSStreetNames[s], NSSpeedKmh[s]);
					add({ cx - off, 0.f, z1 }, { cx - off, 0.f, z0 }, NSStreetNames[s], NSSpeedKmh[s]);
				}
			}

			for (std::size_t c = 0; c < EWStreetZ.size(); c++)
			{
				for (std::size_t i = 0; i + 1 < NSStreetX.size(); i++)
				{
					const float x0 = NSStreetX[i] + JunctionGap, x1 = NSStreetX[i + 1] - JunctionGap, zc = EWStreetZ[c];
					add({ x0, 0.f, zc - CrossLaneOffset }, { x1, 0.f, zc - CrossLaneOffset }, EWStreetNames[c], EWSpeedKmh);
					add({ x1, 0.f, zc + CrossLaneOffset }, { x0, 0.f, zc + CrossLaneOffset }, EWStreetNames[c], EWSpeedKmh);
				}
			}

			for (Lane& p : lanes)
			{
				const Vec3 j = JunctionCentre(p.b);
				for (const Lane& q : lanes)
				{
					if (&q == &p) { continue; }
					if (SqrMagnitude(JunctionCentre(q.a) - j) > 1.f) { continue; }
					if (SqrMagnitude(q.a - j) > 16.f * 16.f || SqrMagnitude(p.b - j) > 16.f * 16.f) { continue; }
					if (Dot(q.Dir(), q.a - j) < 0.f) { continue; }
					if (Dot(p.Dir(), j - p.b) < 0.f) { continue; }
					if (Dot(p.Dir(), q.Dir()) < -0.9f) { continue; }
					if (p.nextCount < LaneMaxNext) { p.next[static_cast<std::size_t>(p.nextCount)] = q.id; }
					p.nextCount++;
				}
			}
			return lanes;
		}
	}

	inline const std::array<Lane, LaneCount>& Lanes()
	{
		static const std::array<Lane, LaneCount> lanes = detail::BuildLanes();
		return lanes;
	}

	struct ParkSlot { Vec3 pos{}; float yaw = 0.f; std::string_view street{}; };
	inline constexpr int ParkSlotCapacity = 134;

	struct ParkSlotList
	{
		std::array<ParkSlot, ParkSlotCapacity> slots{};
		int count = 0;
		constexpr const ParkSlot* begin() const { return slots.data(); }
		constexpr const ParkSlot* end() const { return slots.data() + count; }
	};

	namespace detail
	{
		constexpr void AddSlot(ParkSlotList& s, Vec3 pos, float yaw, std::string_view street)
		{

			for (const Spot& b : BikeSpots) { if (Abs(pos.x - b.pos.x) < 2.6f && Abs(pos.z - b.pos.z) < 4.8f) { return; } }
			if (s.count < ParkSlotCapacity) { s.slots[static_cast<std::size_t>(s.count)] = { pos, yaw, street }; }
			s.count++;
		}
		constexpr void AddRow(ParkSlotList& s, float x, float yaw, std::string_view street)
		{
			for (float sign : { -1.f, 1.f })
			{
				for (float z = BlockZ0 + 9.f; z <= BlockZ1 - 9.f; z += 6.4f) { AddSlot(s, { x, 0.f, sign * z }, yaw, street); }
			}
		}
		constexpr ParkSlotList BuildSlots()
		{
			ParkSlotList s{};
			AddRow(s, OceanDriveX - OceanParkOffset, 180.f, "OCEAN DRIVE");

			AddRow(s, CollinsX - CollinsParkOffset, 180.f, "COLLINS AVENUE");
			AddRow(s, CollinsX + CollinsParkOffset, 0.f, "COLLINS AVENUE");

			for (float x = -42.f; x <= -15.f; x += 3.f)
			{
				AddSlot(s, { x, 0.15f, 163.5f }, 0.f, "PIER LOT");
				AddSlot(s, { x, 0.15f, 178.5f }, 180.f, "PIER LOT");
			}
			return s;
		}
	}

	inline constexpr ParkSlotList ParkSlots = detail::BuildSlots();

	struct Zone { std::string_view name; Rect rect; float weight; SurfaceType surface; };

	inline constexpr std::array<Zone, 14> PedZones = { {
		{ "ocean_w_sidewalk", Rect::MinMax(-10.f, -185.f, -5.5f, 185.f), 3.f, SurfaceType::Concrete },
		{ "ocean_e_sidewalk", Rect::MinMax(5.5f, -196.f, 9.f, 196.f), 2.f, SurfaceType::Concrete },
		{ "promenade", Rect::MinMax(29.f, -196.f, 37.f, 130.f), 3.f, SurfaceType::Concrete },
		{ "park", Rect::MinMax(10.f, -196.f, 44.f, 130.f), 1.f, SurfaceType::Grass },
		{ "beach", Rect::MinMax(62.f, -225.f, 124.f, 140.f), 2.f, SurfaceType::Sand },
		{ "beach_north", Rect::MinMax(62.f, 160.f, 124.f, 225.f), 0.6f, SurfaceType::Sand },
		{ "pier", Rect::MinMax(45.f, 144.5f, 250.f, 155.5f), 1.5f, SurfaceType::Wood },
		{ "pier_plaza", PierPlaza, 1.5f, SurfaceType::Concrete },
		{ "collins_e_sidewalk", Rect::MinMax(-95.25f, -185.f, -92.25f, 185.f), 1.5f, SurfaceType::Concrete },
		{ "collins_w_sidewalk", Rect::MinMax(-110.25f, -185.f, -106.75f, 185.f), 1.f, SurfaceType::Concrete },
		{ "baywalk", Rect::MinMax(-175.f, -196.f, -165.f, 196.f), 1.5f, SurfaceType::Concrete },
		{ "south_park", Rect::MinMax(-170.f, -234.f, 55.f, -202.f), 1.2f, SurfaceType::Grass },
		{ "marina", Rect::MinMax(-170.f, 202.f, 20.f, 234.f), 0.8f, SurfaceType::Concrete },
		{ "marina_dock", Rect::MinMax(-236.f, 212.5f, -176.f, 215.5f), 0.4f, SurfaceType::Wood },
	} };

	inline std::string_view District(Vec3 p)
	{
		if ((p.x > PierX0 && Abs(p.z - PierZ) <= PierHalfWidth + 1.f) || PierHead.Contains(p.x, p.z)) { return "SUNSET PIER"; }
		if (p.x < BayWallX - 0.5f) { return (p.z > 190.f && p.x > MarinaDockX0 - 6.f) ? "MARINA" : "BISCAYNE BAY"; }
		if (p.x > WaterlineXAt(p.z) - 2.f || Abs(p.z) > TipZ + 2.f) { return "ATLANTIC OCEAN"; }
		if (p.z < -TipInnerZ) { return "SOUTH POINTE PARK"; }
		if (p.z > TipInnerZ) { return "MARINA"; }
		if (p.x > DuneX0) { return "SOUTH BEACH"; }
		if (p.x > ParkX0) { return "PALM PARK"; }
		if (p.x > OceanLotsX0) { return "OCEAN DRIVE"; }
		if (p.x > AlleyX0) { return "BACK ALLEY"; }
		if (p.x > WestLotsX0) { return "COLLINS AVENUE"; }
		return "BAYSIDE";
	}

	constexpr std::string_view Street(Vec3 p)
	{
		for (std::size_t i = 0; i < EWStreetZ.size(); i++) { if (Abs(p.z - EWStreetZ[i]) < 9.f && p.x < 10.f && p.x > BayWallX) { return EWStreetNames[i]; } }
		for (std::size_t i = 0; i < NSStreetX.size(); i++) { if (Abs(p.x - NSStreetX[i]) < 11.f && Abs(p.z) < 200.f) { return NSStreetNames[i]; } }
		return {};
	}
}

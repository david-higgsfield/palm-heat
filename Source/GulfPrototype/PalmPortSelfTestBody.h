#pragma once

#include "ph/Contracts.h"
#include "ph/Core.h"
#include "ph/GameRules.h"
#include "ph/Heat.h"
#include "ph/MiamiMap.h"
#include "ph/Peds.h"
#include "ph/Pickups.h"
#include "ph/TrafficDriver.h"
#include "ph/TrafficGraph.h"
#include "ph/TrafficJunctions.h"
#include "ph/VehicleModels.h"
#include "ph/VehicleSim.h"
#include "ph/VehicleSpecs.h"
#include "ph/Weapons.h"

namespace PHCoreSelfTest
{

	static_assert(ph::map::LotCount == 33);
	static_assert(ph::map::ParkSlots.count == 127);
	static_assert(ph::map::Junctions.size() == 15);
	static_assert(ph::map::FindLot("NE_POLICE") != nullptr && ph::map::FindLot("NE_POLICE")->kind == ph::map::LotKind::Civic);
	static_assert(ph::vehicle::kModelCount == 22);
	static_assert(ph::vehicle::TuningFor(*ph::vehicle::FindModel("SwatTruck")).heavy);
	static_assert(ph::vehicle::TuningFor(*ph::vehicle::FindModel("PoliceSUV")).layout == ph::vehicle::DriveLayout::AWD);
	static_assert(ph::SurfaceOfLayer(ph::Layers::Vehicle) == ph::SurfaceType::Metal);
	static_assert(ph::weapon::All.size() == 6 && ph::weapon::Get("magnum") == ph::weapon::Get("revolver") && ph::weapon::Get("rocket") == ph::weapon::BySlot(ph::weapon::Get("rpg")->slot));
	static_assert(ph::weapon::RoundToInt(2.5f) == 2 && ph::weapon::RoundToInt(3.5f) == 4);
	static_assert(ph::heat::Points(ph::CrimeType::CopMurder) == 90.f && ph::heat::MinLevel(ph::CrimeType::Explosion) == 3);
	static_assert([] { ph::NetRandom r(4242); return r.Next(); }() == 1834865992);
	static_assert(ph::game::LayersCollide(ph::Layers::Character, ph::Layers::Vehicle) && !ph::game::LayersCollide(ph::Layers::Character, ph::Layers::Ragdoll) && !ph::game::LayersCollide(ph::Layers::Trigger, ph::Layers::Props));
	static_assert(ph::game::RespawnPoint(false).yaw == 270.f && ph::pickup::Spawned(ph::pickup::Kind::Cash, "", 40, 30.f).respawn == 0.f);

	struct EmptyWorld
	{
		int CopCount() const { return 0; }
		ph::heat::CopInfo Cop(int) const { return {}; }
		ph::EntityId SpawnCop(ph::Vec3, float, bool, ph::WeaponClass) { return ph::kNoEntity; }
		void SetCopFlanker(ph::EntityId, bool) {}
		void SetCopCrewCar(ph::EntityId, ph::EntityId) {}
		bool Blocked(ph::Vec3, ph::Vec3) const { return false; }
		bool Visible(ph::Vec3) const { return false; }
		ph::Vec3 ViewDir() const { return ph::kForward; }
		bool TrafficNear(ph::Vec3, float) const { return false; }
		bool CanSpawnCar() const { return true; }
		ph::EntityId SpawnPoliceCar(ph::Vec3, ph::Vec3) { return ph::kNoEntity; }
		bool CarExists(ph::EntityId) const { return false; }
		bool CarActive(ph::EntityId) const { return false; }
		ph::Vec3 CarPosition(ph::EntityId) const { return {}; }
		ph::Vec3 CarForward(ph::EntityId) const { return ph::kForward; }
		ph::Vec3 CarRight(ph::EntityId) const { return ph::kRight; }
		bool IsSwatVan(ph::EntityId) const { return false; }
		void CarHold(ph::EntityId, float) {}
		int PatrolUnitCount() const { return 0; }
		ph::EntityId PatrolUnit(int) const { return ph::kNoEntity; }
		bool CanSpawnHeli() const { return true; }
		ph::EntityId SpawnPoliceHeli(ph::Vec3) { return ph::kNoEntity; }
		bool HeliActive(ph::EntityId) const { return false; }
		ph::Vec3 HeliPosition(ph::EntityId) const { return {}; }
		bool HeliHasBeam() const { return false; }
		bool HeliBeamOnPlayer() const { return false; }
		int FindWitnesses(ph::Vec3, float, float, ph::EntityId, int, int) { return 0; }
		bool NavSample(ph::Vec3 p, float, ph::Vec3& onNav) const { onNav = p; return true; }
		bool NavSampleXZ(float x, float z, float, ph::Vec3& onNav) const { onNav = { x, 0.f, z }; return true; }
		float PathLength(ph::Vec3 a, ph::Vec3 b) const { return ph::Distance(a, b); }
		bool IsCarriageway(ph::Vec3) const { return false; }
	};

	struct EmptyRoad
	{
		ph::traffic::LyingTable lying;
		float Value() const { return 0.5f; }
		float Range(float a, float b) const { return a + (b - a) * 0.5f; }
		int RangeInt(int a, int) const { return a; }
		int CarCount() const { return 0; }
		ph::traffic::OtherCar Car(int) const { return {}; }
		bool FindCar(ph::EntityId, ph::traffic::OtherCar&) const { return false; }
		bool DriverOf(ph::EntityId, ph::traffic::OtherDriver&) const { return false; }
		int ForeignCount() const { return 0; }
		ph::traffic::ForeignBody Foreign(int) const { return {}; }
		bool FindForeign(ph::EntityId, ph::traffic::ForeignBody&) const { return false; }
		int ForeignBoxes(ph::EntityId, ph::traffic::Box*, int) const { return 0; }
		int OverlapVehicles(ph::Vec3, ph::Vec3, float, ph::traffic::VehicleHit*, int) const { return 0; }
		int OverlapPeople(ph::Vec3, ph::Vec3, float, ph::traffic::PersonHit*, int) const { return 0; }
		bool SolidBehind(ph::Vec3, ph::Vec3, ph::Quat) const { return false; }
		bool WalkersIn(ph::Vec3, ph::Vec3, float) const { return false; }
		bool RequestJunction(int, int, int, ph::Vec3) const { return true; }
		void ReleaseJunction(int) {}
		bool ForeignCrossing(int, ph::Vec3, bool) const { return false; }
		bool IsRed(int, ph::Vec3) const { return false; }
		ph::traffic::LyingTable& Lying() { return lying; }
		void PassOver(ph::EntityId, float) {}
		ph::traffic::PlayerInfo Player() const { return {}; }
	};

	[[maybe_unused]] static float Touch()
	{
		float sum = 0.f;
		{
			using namespace ph::vehicle;
			Car car; State st; Setup(car, st, Models[0], TuningFor(Models[0]));
			Pose pose; Situation sit; RayPlan plan; RayHits hits{}; StepOutput out;
			if (StepBegin(car, st, pose, sit, kFixedDt, 0.f, plan)) { StepEnd(car, st, pose, sit, hits, kFixedDt, 0.f, out); }
			sum += static_cast<float>(ph::map::Lanes().size()) + car.mass + out.force.x + ph::map::TerrainHeight(50.f, 10.f);
		}
		{
			using namespace ph::weapon;
			const WeaponDef& gun = All[0];
			Ammo ammo; Give(gun, ammo);
			sum += HitDamage(gun, 20.f, HitZone::Head) + ShotCone(gun, BaseSpread(gun, true, 0.f, true, false), true) + SpreadDirection(ph::kForward, 2.f, { 0.3f, 0.1f }).z + static_cast<float>(ammo.mag)
				+ ExplosionHit({ 1.f, 0.f, 2.f }, ExplosionDefaultRadius, ExplosionDefaultDamage).amount;
		}
		{
			using namespace ph::heat;
			Config cfg; State st; EmptyWorld world; Player player; player.exists = true; player.inVehicle = true; player.velocity = { 0.f, 0.f, 12.f };
			Scene<EmptyWorld> scene{ st, cfg, world, player, 1.f };
			OnGunshot(st, cfg, scene, player.position, 40.f, 1.f, player); OnExplosion(st, cfg, scene, player.position, 1.f, player);
			OnActorHit(st, cfg, scene, 7, player.position, false, ph::DamageKind::Bullet, 1.f, player); OnActorKilled(st, cfg, scene, 7, player.position, false, 1.f, player);
			NearMiss(st, cfg, scene, player.position, 8, 1.f, player); DriverEvicted(st, cfg, scene, 9, player.position, 1.f, player);
			WitnessCalled(st, cfg, 1, 1.f, player); WitnessLost(st, 1); OnEnteredVehicle(st); GunPointedAt(st, cfg, 1.f, player); CopProvoked(st, cfg, 1.f, player);
			SetLevel(st, cfg, 4, 1.f, player);
			for (int i = 0; i < 30; i++) { Update(st, cfg, world, 0.05f, 1.f + 0.05f * static_cast<float>(i), player); }
			scene.SpawnCrew(ph::kNoEntity, player.position, 2);
			sum += static_cast<float>(st.level) + scene.SearchPoint(player.position, 1).x + scene.ReleasePoint().z + (scene.Roadblock() ? 1.f : 0.f) + AccuracyFactor(st, cfg) + HudCooldown01(st, cfg);
			st.busting = true;
			sum += static_cast<float>(BustStep(st, cfg, 0.05f, 100).fine) + static_cast<float>(NextOfficer(st, cfg, 0, 0, 0, false, 1.f, [] { return 0.5; }).gun == ph::WeaponClass::Rifle);
		}
		{
			ph::pickup::Def def; def.kind = ph::pickup::Kind::Ammo; ph::pickup::State st; ph::weapon::Inventory inv; ph::HealthState health; int money = 0;
			ph::weapon::ArmFull(inv); inv.slots[1].reserve = 0;
			sum += static_cast<float>(ph::pickup::Take(def, st, inv, health, money, 1.f).added) + ph::pickup::BeamWanted({}, { 1.5f, 0.f, 0.f }) + ph::pickup::BobOffset(st, 1.f);
			ph::game::SlowMo slow; ph::game::RequestSlowMo(slow, ph::game::kDeathSlowScale, ph::game::kDeathSlowSeconds); ph::game::DeathSequence death;
			sum += ph::game::FixedDt(ph::game::TimeScale(slow, ph::game::GameState::Playing, false)) + ph::game::FadeWeight(0.5f) + (ph::game::DeathStep(death, 0.05f, 0.f).start ? 1.f : 0.f)
				+ ph::game::SpeedFxStep(0.f, 120.f, ph::game::GameState::Playing, 0.016f);
		}
		{
			using namespace ph::traffic;
			DriverState ds; SelfCar self; self.id = 1; EmptyRoad road;
			self.position = Lane(0).a + Lane(0).dir * 5.f; self.rotation = ph::YawRotation(ph::Atan2(Lane(0).dir.x, Lane(0).dir.z) * ph::kRad2Deg);
			Driver<EmptyRoad> driver{ ds, self, road, 1.f };
			driver.Start(); driver.StartOnLane(0, 5.f);
			for (int i = 0; i < 20; i++) { sum += driver.Step(ph::game::kBaseFixedDt).input.throttle; }
			driver.OnGunshot(self.position, 30.f); driver.OnExplosion(self.position); driver.QAFreeze(1.f); driver.QAForget(); driver.OnDriverChanged(false);
			sum += driver.RouteOffset() + driver.RouteSpeedLimit() + (driver.Waiting() ? 1.f : 0.f) + (driver.Relocalize() ? 1.f : 0.f) + static_cast<float>(ds.routeCount);
			driver.ResetForReuse();
			JunctionState junction;
			const bool in = RequestJunction(junction, 1, false, 0, Lane(0).next[0], SignalNow::None, 1.f, [](ph::EntityId) { return true; });
			ReleaseJunction(junction, 1);
			sum += (in ? 1.f : 0.f) + SignalOf(1).TimeToGreen(ph::kForward, 3.f) + (ForeignCrossing(0, ph::kForward, false, 1, 0, [](int) { return ForeignBody{}; }) ? 1.f : 0.f)
				+ (RetireCar(ds, false, 0.f, 0.f, false, 0.f, true, true, 1.f, [] { return 0.5; }) ? 1.f : 0.f);
			{
				using namespace ph::ped;
				ph::NetRandom rng(5); Traits traits = RollTraits(rng); Mind mind; mind.state = State::Walk; ThreatLog log;
				log.Add(self.position, ShotThreatRadius(0.f), 2, ThreatKind::Shot, 1.f);
				const ThreatReaction tr = ReactToThreat(mind, traits, ThreatKind::Shot, self.position, 12.f, 1.f, rng);
				const FleePlan plan = FleeBegin(mind, 1.f, tr.scream, false, false, rng); FleeResult(mind, 1.f, true, rng);
				sum += plan.distance + static_cast<float>(ThinkFlee(mind, 30.f, true, false, 9.f, rng)) + static_cast<float>(OnAimedAt(mind, traits, self.position, 5.f, false, 9.f, rng).what)
					+ static_cast<float>(ThinkHandsUp(mind, traits, 4.f, 20.f).cash) + static_cast<float>(BecomeWitness(mind, 1, self.position, true, false, false, 30.f, 9.f));
				StartPhone(mind, false, rng); StartCower(mind, false, rng); StartFight(mind, 9.f, rng);
				sum += static_cast<float>(ThinkPhone(mind, 99.f)) + ThinkFight(mind, traits, true, false, 1.f, 1.f, 0.f, self.position, 10.f, rng).damage
					+ static_cast<float>(Greeted(mind, traits, true, false, false, false, 9.f, rng).replies) + static_cast<float>(Taunted(mind, traits, self.position, true, false, false, false, 9.f, rng).what)
					+ static_cast<float>(Bumped(mind, traits, 5.f, false, 20.f, rng).what) + Evicted(mind, traits, self.position, true, false, 9.f).dashSpeed + static_cast<float>(StaggerOver(mind, false, 99.f))
					+ static_cast<float>(OnDamage(mind, traits, ph::DamageInfo{}, self.position, false, false, true, 0.9f, 9.f, rng).what) + static_cast<float>(OnGotUp(mind, traits, 0.9f, true, 99.f))
					+ CopTraits(rng, true).runSpeed + (Senses(log.Get(log.seq), 10.f, true) ? 1.f : 0.f) + (DodgedCar(mind, 10.f, true, 9.f).nearMiss ? 1.f : 0.f);
			}
			float along = 0.f; int hops = 0;
			const int lane = ph::traffic::Nearest(ph::map::PlayerStart, ph::kForward, along);
			sum += static_cast<float>(lane + NextToward(0, 5, true, hops)) + ph::traffic::GetTurn(0, ph::traffic::Lane(0).next[0]).len + (ph::traffic::IsBend(0) ? 1.f : 0.f);
		}
		return sum;
	}
}

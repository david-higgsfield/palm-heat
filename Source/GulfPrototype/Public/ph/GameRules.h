#pragma once

#include "ph/MiamiMap.h"

namespace ph::game
{

	enum class GameState : std::uint8_t { Boot, Title, Playing, Paused, Dead };

	constexpr bool InputEnabled(GameState s) { return s == GameState::Playing; }

	constexpr bool CursorLocked(GameState s) { return s == GameState::Playing || s == GameState::Dead; }

	inline constexpr float kBaseFixedDt = 1.f / 60.f;
	inline constexpr int kSolverIterations = 8, kSolverVelocityIterations = 2;
	inline constexpr float kBounceThreshold = 1.5f;
	inline constexpr float kGravityY = -9.81f, kSleepThreshold = 0.005f, kContactOffset = 0.01f;

	constexpr bool LayersCollide(int a, int b)
	{
		const auto nothing = [](int l) { return l == Layers::VehicleWheel || l == Layers::FirstPerson || l == Layers::PlayerBody || l == Layers::Detail || l == Layers::UI; };
		if (nothing(a) || nothing(b)) { return false; }
		if (a == Layers::Trigger || b == Layers::Trigger)
		{
			const int other = a == Layers::Trigger ? b : a;
			return other == Layers::Character || other == Layers::Vehicle;
		}
		const auto pair = [a, b](int x, int y) { return (a == x && b == y) || (a == y && b == x); };
		if (pair(Layers::Character, Layers::Ragdoll) || pair(Layers::Character, Layers::Debris) || pair(Layers::Debris, Layers::Debris) || pair(Layers::Ragdoll, Layers::Debris)) { return false; }
		return true;
	}

	inline constexpr float kRealDtCap = 0.05f;

	inline constexpr float kFadeDtCap = 0.25f;
	constexpr float RealDt(float unscaledDt, GameState s) { return s == GameState::Paused ? 0.f : Min(unscaledDt, kRealDtCap); }
	constexpr float FadeDt(float unscaledDt, GameState s) { return s == GameState::Paused ? 0.f : Min(unscaledDt, kFadeDtCap); }

	struct SlowMo { float scale = 1.f, timer = 0.f; };
	inline constexpr float kWheelTimeScale = 0.2f;
	inline constexpr float kSlowRecover = 0.35f;

	constexpr void RequestSlowMo(SlowMo& m, float scale, float realSeconds)
	{
		scale = Clamp(scale, 0.05f, 1.f);
		if (m.timer > 0.f && scale > m.scale && realSeconds < m.timer) { return; }
		m.scale = scale; m.timer = realSeconds;
	}
	constexpr void ClearSlowMo(SlowMo& m) { m.timer = 0.f; m.scale = 1.f; }

	constexpr void TickSlowMo(SlowMo& m, float unscaledDt, GameState s)
	{
		if (s == GameState::Paused) { return; }
		if (m.timer > 0.f) { m.timer -= unscaledDt; if (m.timer <= 0.f) { m.timer = 0.f; } }
		else if (m.scale < 1.f) { m.scale = MoveTowards(m.scale, 1.f, RealDt(unscaledDt, s) / kSlowRecover); }
	}

	constexpr float TimeScale(const SlowMo& m, GameState s, bool wheelOpen)
	{
		if (s == GameState::Paused) { return 0.f; }
		return wheelOpen ? Min(m.scale, kWheelTimeScale) : m.scale;
	}

	constexpr float FixedDt(float timeScale) { return kBaseFixedDt * Max(timeScale, 0.05f); }

	inline constexpr float kDeathSlowScale = 0.28f, kDeathSlowSeconds = 2.4f;
	inline constexpr float kDeathHoldSeconds = 4.2f;
	inline constexpr float kFadeSeconds = 0.55f;
	inline constexpr float kRespawnDarkSeconds = 0.25f;

	inline constexpr float kDeathFadeSpeed = 1.f / Max(0.05f, kFadeSeconds);
	struct DeathSequence { int stage = 0; float t = 0.f; };
	struct DeathEvents { bool start = false, fadeOut = false, respawn = false, fadeIn = false, done = false; };

	constexpr DeathEvents DeathStep(DeathSequence& d, float realDt, float fade01)
	{
		DeathEvents e;
		if (d.stage == 0) { e.start = true; d.stage = 1; d.t = 0.f; }
		if (d.stage == 1)
		{
			if (d.t < kDeathHoldSeconds) { d.t += realDt; return e; }
			e.fadeOut = true; d.stage = 2;
		}
		if (d.stage == 2)
		{
			if (fade01 < 0.999f) { return e; }
			e.respawn = true; d.stage = 3; d.t = 0.f;
		}
		if (d.stage == 3)
		{
			if (d.t < kRespawnDarkSeconds) { d.t += realDt; return e; }
			e.fadeIn = true; e.done = true; d.stage = 4;
		}
		return e;
	}

	struct SpawnPoint { Vec3 position{}; float yaw = 0.f; };
	constexpr SpawnPoint RespawnPoint(bool atStart) { return atStart ? SpawnPoint{ map::PlayerStart, map::PlayerStartYaw } : SpawnPoint{ map::Hospital, 270.f }; }

	inline constexpr float kSpawnProbeUp = 1.5f, kRespawnProbeUp = 1.5f, kTeleportProbeUp = 1.1f, kGroundProbeUp = 3.f, kGroundProbeBelow = 60.f;
	constexpr Vec3 GroundPoint(Vec3 p, bool hit, Vec3 hitPoint) { return hit ? hitPoint : p; }

	inline constexpr float kFellOutY = -40.f;
	constexpr bool FellOut(float playerY, GameState s) { return playerY < kFellOutY && s != GameState::Dead; }
	constexpr SpawnPoint FellOutPoint(Vec3 lastSafeGround) { return { SqrMagnitude(lastSafeGround) > 0.01f ? lastSafeGround : map::PlayerStart, map::PlayerStartYaw }; }

	struct Fade { float value = 0.f, target = 0.f, speed = 2.f; };
	constexpr void FadeTo(Fade& f, float target01, float seconds) { f.target = Clamp01(target01); f.speed = 1.f / Max(0.02f, seconds); }
	constexpr void FadeTick(Fade& f, float fadeDt) { f.value = MoveTowards(f.value, f.target, f.speed * fadeDt); }

	inline constexpr float kFadeExposureEV = -16.f;
	inline float FadeWeight(float f)
	{
		if (f <= 0.f) { return 0.f; }
		if (f >= 0.995f) { return 1.f; }
		const float log2 = static_cast<float>(std::log(static_cast<double>(1.f - f)) / std::log(2.0));
		return Clamp01(-2.2f * log2 / 16.f);
	}

	inline constexpr float kMoodSaturation = -55.f, kMoodContrast = 10.f, kMoodPerSecond = 1.5f;
	inline constexpr Vec3 kMoodFilter{ 1.f, 0.86f, 0.84f };

	inline constexpr float kTitleDipSeconds = 0.28f, kTitleRiseSeconds = 0.6f, kTitleHudDelay = 0.3f, kTitleWarmupWaitMax = 20.f, kTitleDipExtra = 0.04f;

	inline constexpr float kSpeedFxFromKmh = 70.f, kSpeedFxFullKmh = 190.f, kSpeedBlurIntensity = 1.5f, kSpeedChromatic = 0.22f;

	inline float SpeedFxStep(float current, float kmh, GameState s, float realDt)
	{
		const float want = s == GameState::Playing ? InverseLerp(kSpeedFxFromKmh, kSpeedFxFullKmh, kmh) : 0.f;
		return Lerp(current, want * want * (3.f - 2.f * want), 1.f - Exp(-3.f * realDt));
	}
	constexpr float SpeedFxWeight(float smoothed) { return smoothed < 0.003f ? 0.f : smoothed; }
	constexpr float HudArmor01(float armor) { return Clamp01(armor / 100.f); }

	constexpr bool CrosshairVisible(GameState s, bool aiming, bool firstPerson, bool inVehicle) { return s == GameState::Playing && (aiming || (firstPerson && !inVehicle)); }
}

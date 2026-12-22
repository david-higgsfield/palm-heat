#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ph
{

	inline constexpr float kPi = 3.14159274f;
	inline constexpr float kDeg2Rad = kPi * 2.f / 360.f;
	inline constexpr float kRad2Deg = 1.f / kDeg2Rad;

	constexpr float Abs(float v) { return v < 0.f ? -v : v; }
	constexpr float Min(float a, float b) { return a < b ? a : b; }
	constexpr float Max(float a, float b) { return a > b ? a : b; }
	constexpr int MinI(int a, int b) { return a < b ? a : b; }
	constexpr int MaxI(int a, int b) { return a > b ? a : b; }
	constexpr float Sign(float v) { return v >= 0.f ? 1.f : -1.f; }
	constexpr float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
	constexpr int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
	constexpr float Clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	constexpr float Lerp(float a, float b, float t) { return a + (b - a) * Clamp01(t); }
	constexpr float LerpUnclamped(float a, float b, float t) { return a + (b - a) * t; }
	constexpr float InverseLerp(float a, float b, float v) { return a != b ? Clamp01((v - a) / (b - a)) : 0.f; }
	constexpr float SmoothStep(float from, float to, float t)
	{
		t = Clamp01(t);
		t = -2.f * t * t * t + 3.f * t * t;
		return to * t + from * (1.f - t);
	}
	constexpr float MoveTowards(float current, float target, float maxDelta)
	{
		return Abs(target - current) <= maxDelta ? target : current + Sign(target - current) * maxDelta;
	}

	inline float Sin(float v) { return static_cast<float>(std::sin(static_cast<double>(v))); }
	inline float Cos(float v) { return static_cast<float>(std::cos(static_cast<double>(v))); }
	inline float Tan(float v) { return static_cast<float>(std::tan(static_cast<double>(v))); }
	inline float Asin(float v) { return static_cast<float>(std::asin(static_cast<double>(v))); }
	inline float Acos(float v) { return static_cast<float>(std::acos(static_cast<double>(v))); }
	inline float Atan(float v) { return static_cast<float>(std::atan(static_cast<double>(v))); }
	inline float Atan2(float y, float x) { return static_cast<float>(std::atan2(static_cast<double>(y), static_cast<double>(x))); }
	inline float Exp(float v) { return static_cast<float>(std::exp(static_cast<double>(v))); }
	inline float Log(float v) { return static_cast<float>(std::log(static_cast<double>(v))); }
	inline float Pow(float v, float p) { return static_cast<float>(std::pow(static_cast<double>(v), static_cast<double>(p))); }
	inline float Sqrt(float v) { return static_cast<float>(std::sqrt(static_cast<double>(v))); }
	inline float Floor(float v) { return static_cast<float>(std::floor(static_cast<double>(v))); }
	inline float Ceil(float v) { return static_cast<float>(std::ceil(static_cast<double>(v))); }
	inline float Repeat(float t, float length) { return Clamp(t - Floor(t / length) * length, 0.f, length); }
	inline float DeltaAngle(float current, float target)
	{
		float d = Repeat(target - current, 360.f);
		if (d > 180.f) { d -= 360.f; }
		return d;
	}
	inline float LerpAngle(float a, float b, float t)
	{
		float d = Repeat(b - a, 360.f);
		if (d > 180.f) { d -= 360.f; }
		return a + d * Clamp01(t);
	}

	struct Vec2 { float x = 0, y = 0; };

	struct Vec3 { float x = 0, y = 0, z = 0; };
	constexpr Vec3 operator+(Vec3 a, Vec3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	constexpr Vec3 operator-(Vec3 a, Vec3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	constexpr Vec3 operator-(Vec3 a) { return { -a.x, -a.y, -a.z }; }
	constexpr Vec3 operator*(Vec3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
	constexpr Vec3 operator*(float s, Vec3 a) { return { a.x * s, a.y * s, a.z * s }; }
	constexpr Vec3 operator/(Vec3 a, float s) { return { a.x / s, a.y / s, a.z / s }; }
	constexpr Vec3& operator+=(Vec3& a, Vec3 b) { a = a + b; return a; }
	constexpr Vec3& operator-=(Vec3& a, Vec3 b) { a = a - b; return a; }
	constexpr Vec3& operator*=(Vec3& a, float s) { a = a * s; return a; }
	constexpr float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	constexpr Vec3 Cross(Vec3 l, Vec3 r) { return { l.y * r.z - l.z * r.y, l.z * r.x - l.x * r.z, l.x * r.y - l.y * r.x }; }
	constexpr float SqrMagnitude(Vec3 a) { return Dot(a, a); }
	inline float Length(Vec3 a) { return Sqrt(Dot(a, a)); }
	inline float Distance(Vec3 a, Vec3 b) { return Length(a - b); }

	inline Vec3 Normalized(Vec3 a)
	{
		const float m = Length(a);
		return m > 1e-5f ? a / m : Vec3{};
	}
	constexpr Vec3 LerpV(Vec3 a, Vec3 b, float t) { t = Clamp01(t); return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; }

	constexpr Vec3 ProjectOnPlane(Vec3 v, Vec3 n)
	{
		const float sq = Dot(n, n);
		if (sq < 1.401298e-45f) { return v; }
		const float d = Dot(v, n);
		return { v.x - n.x * d / sq, v.y - n.y * d / sq, v.z - n.z * d / sq };
	}

	inline constexpr Vec3 kUp{ 0.f, 1.f, 0.f };
	inline constexpr Vec3 kForward{ 0.f, 0.f, 1.f };
	inline constexpr Vec3 kRight{ 1.f, 0.f, 0.f };

	inline Vec3 ForwardFromYaw(float yawDeg)
	{
		const float r = yawDeg * kDeg2Rad;
		return { Sin(r), 0.f, Cos(r) };
	}

	struct Quat { float x = 0, y = 0, z = 0, w = 1; };
	constexpr Quat operator*(Quat l, Quat r)
	{
		return { l.w * r.x + l.x * r.w + l.y * r.z - l.z * r.y, l.w * r.y + l.y * r.w + l.z * r.x - l.x * r.z,
			l.w * r.z + l.z * r.w + l.x * r.y - l.y * r.x, l.w * r.w - l.x * r.x - l.y * r.y - l.z * r.z };
	}

	constexpr Vec3 operator*(Quat q, Vec3 p)
	{
		const float x = q.x * 2.f, y = q.y * 2.f, z = q.z * 2.f;
		const float xx = q.x * x, yy = q.y * y, zz = q.z * z, xy = q.x * y, xz = q.x * z, yz = q.y * z, wx = q.w * x, wy = q.w * y, wz = q.w * z;
		return { (1.f - (yy + zz)) * p.x + (xy - wz) * p.y + (xz + wy) * p.z,
			(xy + wz) * p.x + (1.f - (xx + zz)) * p.y + (yz - wx) * p.z,
			(xz - wy) * p.x + (yz + wx) * p.y + (1.f - (xx + yy)) * p.z };
	}
	constexpr float Dot(Quat a, Quat b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
	constexpr Quat Inverse(Quat q) { const float n = Dot(q, q); return { -q.x / n, -q.y / n, -q.z / n, q.w / n }; }
	inline Quat NormalizedQ(Quat q)
	{
		const float m = Sqrt(Dot(q, q));
		return m < 1e-12f ? Quat{} : Quat{ q.x / m, q.y / m, q.z / m, q.w / m };
	}

	inline Quat AngleAxis(float degrees, Vec3 axis)
	{
		const float m = Length(axis);
		if (m < 1e-6f) { return {}; }
		axis = axis / m;
		const float h = degrees * kDeg2Rad * 0.5f, sn = Sin(h);
		return { axis.x * sn, axis.y * sn, axis.z * sn, Cos(h) };
	}

	inline Quat YawRotation(float yawDeg) { return AngleAxis(yawDeg, kUp); }

	struct Rect
	{
		float x = 0, y = 0, width = 0, height = 0;
		static constexpr Rect MinMax(float xmin, float ymin, float xmax, float ymax) { return { xmin, ymin, xmax - xmin, ymax - ymin }; }
		constexpr float xMin() const { return x; }
		constexpr float yMin() const { return y; }
		constexpr float xMax() const { return width + x; }
		constexpr float yMax() const { return height + y; }
		constexpr bool Contains(float px, float py) const { return px >= xMin() && px < xMax() && py >= yMin() && py < yMax(); }
	};

	inline int CeilToInt(float v) { return static_cast<int>(std::ceil(static_cast<double>(v))); }
	inline int FloorToInt(float v) { return static_cast<int>(std::floor(static_cast<double>(v))); }

	inline Vec3 ClampMagnitude(Vec3 v, float maxLength)
	{
		const float sq = SqrMagnitude(v);
		if (sq > maxLength * maxLength)
		{
			const float mag = Sqrt(sq);
			const float nx = v.x / mag, ny = v.y / mag, nz = v.z / mag;
			return { nx * maxLength, ny * maxLength, nz * maxLength };
		}
		return v;
	}

	struct NetRandom
	{
		std::int32_t seedArray[56] = {};
		int inext = 0, inextp = 21;

		constexpr explicit NetRandom(std::int32_t seed = 0)
		{
			const std::int32_t kBig = 2147483647, kSeed = 161803398;
			const std::int32_t subtraction = seed == (-kBig - 1) ? kBig : (seed < 0 ? -seed : seed);
			std::int32_t mj = Sub(kSeed, subtraction);
			seedArray[55] = mj;
			std::int32_t mk = 1;
			int ii = 0;
			for (int i = 1; i < 55; i++)
			{
				if ((ii += 21) >= 55) { ii -= 55; }
				seedArray[ii] = mk;
				mk = Sub(mj, mk);
				if (mk < 0) { mk = Add(mk, kBig); }
				mj = seedArray[ii];
			}
			for (int k = 1; k < 5; k++)
			{
				for (int i = 1; i < 56; i++)
				{
					int n = i + 30;
					if (n >= 55) { n -= 55; }
					seedArray[i] = Sub(seedArray[i], seedArray[1 + n]);
					if (seedArray[i] < 0) { seedArray[i] = Add(seedArray[i], kBig); }
				}
			}
		}

		constexpr std::int32_t Next()
		{
			const std::int32_t kBig = 2147483647;
			int a = inext, b = inextp;
			if (++a >= 56) { a = 1; }
			if (++b >= 56) { b = 1; }
			std::int32_t r = Sub(seedArray[a], seedArray[b]);
			if (r == kBig) { r--; }
			if (r < 0) { r = Add(r, kBig); }
			seedArray[a] = r;
			inext = a; inextp = b;
			return r;
		}

		constexpr double NextDouble() { return Next() * (1.0 / 2147483647.0); }

		constexpr std::int32_t Next(std::int32_t maxValue) { return static_cast<std::int32_t>(NextDouble() * maxValue); }

		constexpr std::int32_t Next(std::int32_t minValue, std::int32_t maxValue)
		{
			const std::int64_t range = static_cast<std::int64_t>(maxValue) - minValue;
			if (range <= 2147483647LL) { return static_cast<std::int32_t>(NextDouble() * static_cast<double>(range)) + minValue; }

			std::int32_t result = Next();
			if (Next() % 2 == 0) { result = -result; }
			double d = result;
			d += 2147483646.0;
			d /= 4294967293.0;
			return static_cast<std::int32_t>(static_cast<std::int64_t>(d * static_cast<double>(range)) + minValue);
		}
	private:

		static constexpr std::int32_t Sub(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }
		static constexpr std::int32_t Add(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
	};

	inline constexpr Vec3 kPlayerStart{ -7.6f, 0.15f, 22.f };
	inline constexpr float kPlayerStartYaw = 20.f;
	inline constexpr Vec3 kHeroCarStart{ -4.3f, 0.f, 31.f };
	inline constexpr float kHeroCarStartYaw = 180.f;
}

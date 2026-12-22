#pragma once

#include "ph/MiamiMap.h"

#include <array>

namespace ph::traffic
{
	inline constexpr int kMaxUTurn = 4;
	struct GraphLane
	{
		int id = 0;
		Vec3 a{}, b{}, dir{};
		float len = 0.f, speed = 0.f;
		bool entry = false, exit = false;
		std::string_view street{};
		std::array<int, map::LaneMaxNext> next{}; int nextCount = 0;
		std::array<int, kMaxUTurn> uturn{}; int uturnCount = 0;
		int junctionB = -1, junctionA = -1;
	};

	inline constexpr int kTurnSteps = 10;

	struct Turn { std::array<Vec3, kTurnSteps + 1> pts{}; float len = 0.f, radius = 0.f; bool straight = false; };

	struct Graph
	{
		std::array<GraphLane, map::LaneCount> lanes{};
		std::array<int, map::Junctions.size()> arms{};
	};

	namespace detail
	{

		constexpr int NearestJunction(Vec3 p)
		{
			int best = -1; float bd = 40.f * 40.f;
			for (std::size_t i = 0; i < map::Junctions.size(); i++) { const float d = SqrMagnitude(map::Junctions[i] - p); if (d < bd) { bd = d; best = static_cast<int>(i); } }
			return best;
		}
		inline Graph BuildGraph()
		{
			Graph g;
			const auto& src = map::Lanes();
			for (std::size_t i = 0; i < src.size(); i++)
			{
				const map::Lane& s = src[i]; GraphLane& l = g.lanes[i];
				l.id = s.id; l.a = s.a; l.b = s.b; l.dir = Normalized(s.b - s.a); l.len = Distance(s.a, s.b); l.speed = s.speedLimit; l.entry = s.entry; l.exit = s.exit; l.street = s.street;
				l.next = s.next; l.nextCount = s.nextCount;
				if (!l.exit) { l.junctionB = NearestJunction(l.b); }
				if (!l.entry) { l.junctionA = NearestJunction(l.a); }
			}
			for (const GraphLane& l : g.lanes) { if (l.junctionB >= 0) { g.arms[static_cast<std::size_t>(l.junctionB)]++; } }
			for (GraphLane& l : g.lanes)
			{
				if (l.exit) { continue; }
				for (const GraphLane& o : g.lanes)
				{
					if (&o != &l && !o.entry && o.junctionA == l.junctionB && Dot(o.dir, l.dir) < -0.9f && SqrMagnitude(o.a - l.b) < 9.f * 9.f && l.uturnCount < kMaxUTurn) { l.uturn[static_cast<std::size_t>(l.uturnCount++)] = o.id; }
				}
			}
			return g;
		}

		constexpr float PointSeg(Vec3 p, Vec3 a, Vec3 b)
		{
			const Vec3 ab = b - a; const float t = Clamp01(Dot(p - a, ab) / Max(1e-4f, SqrMagnitude(ab)));
			return SqrMagnitude(a + ab * t - p);
		}
	}

	inline const Graph& Get()
	{
		static const Graph graph = detail::BuildGraph();
		return graph;
	}
	inline const GraphLane& Lane(int id) { return Get().lanes[static_cast<std::size_t>(id)]; }

	inline bool IsBend(int junction) { const Graph& g = Get(); return junction >= 0 && junction < static_cast<int>(g.arms.size()) && g.arms[static_cast<std::size_t>(junction)] <= 2; }

	constexpr bool HeavyOk(const GraphLane& l)
	{
		if (l.len < 30.f) { return false; }
		if (l.street == std::string_view("BAY ROAD") || l.street == std::string_view("COLLINS AVENUE")) { return true; }
		return Abs(l.dir.x) > 0.9f && Max(l.a.x, l.b.x) < map::CollinsX + 1.f;
	}

	inline Turn GetTurn(int from, int to)
	{
		const GraphLane& f = Lane(from); const GraphLane& g = Lane(to);
		Turn t;
		const float dot = Dot(f.dir, g.dir);
		const float chord = Distance(f.b, g.a);
		t.straight = dot > 0.95f;
		const int n = kTurnSteps;
		if (dot < -0.9f)
		{
			const Vec3 mid = (f.b + g.a) * 0.5f + f.dir * (chord * 0.5f + 1.5f);
			const Vec3 ctrl = mid + f.dir * chord * 0.3f;
			for (int i = 0; i <= n; i++)
			{
				const float u = static_cast<float>(i) / static_cast<float>(n);
				t.pts[static_cast<std::size_t>(i)] = (1.f - u) * (1.f - u) * f.b + 2.f * (1.f - u) * u * ctrl + u * u * g.a;
			}
		}
		else
		{
			const float h = chord * (t.straight ? 0.33f : 0.5f);
			const Vec3 p0 = f.b, p1 = f.b + f.dir * h, p2 = g.a - g.dir * h, p3 = g.a;
			for (int i = 0; i <= n; i++)
			{
				const float u = static_cast<float>(i) / static_cast<float>(n), v = 1.f - u;
				t.pts[static_cast<std::size_t>(i)] = v * v * v * p0 + 3.f * v * v * u * p1 + 3.f * v * u * u * p2 + u * u * u * p3;
			}
		}
		for (int i = 0; i < n; i++) { t.len += Distance(t.pts[static_cast<std::size_t>(i)], t.pts[static_cast<std::size_t>(i + 1)]); }
		const float ang = Acos(Clamp(dot, -1.f, 1.f));
		t.radius = ang > 0.2f ? t.len / ang : 1000.f;
		return t;
	}

	constexpr int Movement(int fromLane, int toLane) { return fromLane * 1000 + toLane; }
	inline constexpr float kConflictGap = 2.6f;

	inline float Gap(int a, int b)
	{
		if (a == b || a / 1000 == b / 1000) { return 999.f; }
		const Turn ta = GetTurn(a / 1000, a % 1000), tb = GetTurn(b / 1000, b % 1000);
		float best = 3.40282347e+38f;
		for (const Vec3& p : ta.pts) { for (std::size_t k = 0; k + 1 < tb.pts.size(); k++) { best = Min(best, detail::PointSeg(p, tb.pts[k], tb.pts[k + 1])); } }
		for (const Vec3& p : tb.pts) { for (std::size_t k = 0; k + 1 < ta.pts.size(); k++) { best = Min(best, detail::PointSeg(p, ta.pts[k], ta.pts[k + 1])); } }
		return best < 3.40282347e+38f ? Sqrt(best) : 999.f;
	}

	inline bool Conflict(int a, int b)
	{
		if (a == b || a / 1000 == b / 1000) { return false; }
		const Turn ta = GetTurn(a / 1000, a % 1000), tb = GetTurn(b / 1000, b % 1000);
		const float lim = kConflictGap * kConflictGap;
		for (const Vec3& p : ta.pts) { for (std::size_t k = 0; k + 1 < tb.pts.size(); k++) { if (detail::PointSeg(p, tb.pts[k], tb.pts[k + 1]) < lim) { return true; } } }
		for (const Vec3& p : tb.pts) { for (std::size_t k = 0; k + 1 < ta.pts.size(); k++) { if (detail::PointSeg(p, ta.pts[k], ta.pts[k + 1]) < lim) { return true; } } }
		return false;
	}

	inline int Nearest(Vec3 p, Vec3 heading, float& along, float maxDist = 60.f, bool needHeading = true)
	{
		int best = -1; float bestScore = 3.40282347e+38f; along = 0.f;
		Vec3 h = heading; h.y = 0.f;
		const bool useH = needHeading && SqrMagnitude(h) > 0.01f;
		if (useH) { h = Normalized(h); }
		for (const GraphLane& l : Get().lanes)
		{
			const float s = Clamp(Dot(p - l.a, l.dir), 0.f, l.len);
			Vec3 q = l.a + l.dir * s; q.y = p.y;
			const float d = Distance(q, p);
			if (d > maxDist) { continue; }
			const float score = d + (useH ? (1.f - Dot(h, l.dir)) * 5.f : 0.f);
			if (score < bestScore) { bestScore = score; best = l.id; along = s; }
		}
		return best;
	}

	inline int NextToward(int from, int goal, bool allowUTurn, int& hops)
	{
		hops = 0;
		if (from == goal) { return -1; }
		const Graph& g = Get();
		std::array<int, map::LaneCount> prev{}; prev.fill(-2);
		std::array<int, map::LaneCount> queue{}; int head = 0, tail = 0;
		queue[static_cast<std::size_t>(tail++)] = from; prev[static_cast<std::size_t>(from)] = -1;
		while (head < tail)
		{
			const int c = queue[static_cast<std::size_t>(head++)];
			if (c == goal) { break; }
			const GraphLane& l = g.lanes[static_cast<std::size_t>(c)];
			for (int i = 0; i < l.nextCount; i++) { const int nx = l.next[static_cast<std::size_t>(i)]; if (prev[static_cast<std::size_t>(nx)] == -2) { prev[static_cast<std::size_t>(nx)] = c; queue[static_cast<std::size_t>(tail++)] = nx; } }
			if (allowUTurn) { for (int i = 0; i < l.uturnCount; i++) { const int nx = l.uturn[static_cast<std::size_t>(i)]; if (prev[static_cast<std::size_t>(nx)] == -2) { prev[static_cast<std::size_t>(nx)] = c; queue[static_cast<std::size_t>(tail++)] = nx; } } }
		}
		if (prev[static_cast<std::size_t>(goal)] == -2) { return -1; }
		int step = goal;
		while (prev[static_cast<std::size_t>(step)] != from && prev[static_cast<std::size_t>(step)] >= 0) { step = prev[static_cast<std::size_t>(step)]; hops++; }
		hops++;
		return step;
	}
}

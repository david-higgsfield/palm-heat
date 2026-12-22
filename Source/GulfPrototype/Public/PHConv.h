#pragma once

#include "CoreMinimal.h"
#include "ph/Core.h"

namespace PH
{

	inline FVector ToUE(double Ux, double Uy, double Uz) { return FVector(Uz * 100.0, Ux * 100.0, Uy * 100.0); }

	inline FVector ToUE(const FVector& U) { return FVector(U.Z * 100.0, U.X * 100.0, U.Y * 100.0); }

	inline FVector ToUnity(const FVector& V) { return FVector(V.Y * 0.01, V.Z * 0.01, V.X * 0.01); }

	inline FVector DirToUE(const FVector& U) { return FVector(U.Z, U.X, U.Y); }
	inline FVector DirToUnity(const FVector& V) { return FVector(V.Y, V.Z, V.X); }

	inline FQuat ToUE(const FQuat& Q) { return FQuat(Q.Z, Q.X, Q.Y, Q.W); }
	inline FQuat ToUnity(const FQuat& Q) { return FQuat(Q.Y, Q.Z, Q.X, Q.W); }

	inline FVector ScaleToUE(const FVector& S) { return FVector(S.Z, S.X, S.Y); }

	inline FRotator AnglesToUE(double PitchDown, double Yaw, double Roll = 0.0) { return FRotator(-PitchDown, Yaw, Roll); }

	inline float VFovToHFov(float VFovDeg, float Aspect)
	{
		return FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(VFovDeg) * 0.5f) * Aspect));
	}
	inline float MetersToCm(float M) { return M * 100.f; }
	inline float CmToMeters(float Cm) { return Cm * 0.01f; }

	inline FVector ToUE(const ph::Vec3& U) { return FVector(U.z * 100.0, U.x * 100.0, U.y * 100.0); }

	inline FVector DirToUE(const ph::Vec3& U) { return FVector(U.z, U.x, U.y); }

	inline FQuat ToUE(const ph::Quat& Q) { return FQuat(Q.z, Q.x, Q.y, Q.w); }

	inline ph::Vec3 UnityPos(const FVector& V) { return ph::Vec3{ static_cast<float>(V.Y * 0.01), static_cast<float>(V.Z * 0.01), static_cast<float>(V.X * 0.01) }; }

	inline ph::Vec3 UnityDir(const FVector& V) { return ph::Vec3{ static_cast<float>(V.Y), static_cast<float>(V.Z), static_cast<float>(V.X) }; }

	inline ph::Quat UnityRot(const FQuat& Q) { return ph::Quat{ static_cast<float>(Q.Y), static_cast<float>(Q.Z), static_cast<float>(Q.X), static_cast<float>(Q.W) }; }

	inline FRotator YawToUE(float YawDeg) { return FRotator(0.0, YawDeg, 0.0); }
}

// Copyright KillingMachine / AETHER-X Physics Lab.

#include "DFAetherSingularity.h"
#include "../Player/DFTurretPawn.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADFAetherSingularity::ADFAetherSingularity()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("SingularityOrigin"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	HorizonPrimaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HorizonPrimary"));
	HorizonSecondaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HorizonSecondary"));
	for (UStaticMeshComponent* Horizon : {HorizonPrimaryMesh.Get(), HorizonSecondaryMesh.Get()})
	{
		Horizon->SetupAttachment(Root);
		Horizon->SetStaticMesh(SphereMesh.Object);
		Horizon->SetMaterial(0, BasicMat.Object);
		Horizon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Horizon->SetCastShadow(false);
	}

	AccretionMHDInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("AccretionMHDSwarm"));
	AccretionMHDInstances->SetupAttachment(Root);
	AccretionMHDInstances->SetStaticMesh(SphereMesh.Object);
	AccretionMHDInstances->SetMaterial(0, BasicMat.Object);
	AccretionMHDInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AccretionMHDInstances->SetCanEverAffectNavigation(false);
	AccretionMHDInstances->SetCastShadow(false);

	MergerRadiationLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AccretionThermalLight"));
	MergerRadiationLight->SetupAttachment(Root);
	MergerRadiationLight->SetMobility(EComponentMobility::Movable);
	MergerRadiationLight->SetCastShadows(false);
	MergerRadiationLight->SetLightColor(FLinearColor(0.58f, 0.78f, 1.0f));
	MergerRadiationLight->SetAttenuationRadius(2600.0f);
	MergerRadiationLight->SetIntensity(95000.0f);
}

void ADFAetherSingularity::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Horizon : {HorizonPrimaryMesh.Get(), HorizonSecondaryMesh.Get()})
	{
		if (UMaterialInstanceDynamic* HorizonMID = Horizon->CreateDynamicMaterialInstance(0))
		{
			HorizonMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.005f, 0.006f, 0.01f));
		}
	}

	if (SingularityShaderMaterial)
	{
		DynamicShaderMID = UMaterialInstanceDynamic::Create(SingularityShaderMaterial, this);
		HorizonPrimaryMesh->SetMaterial(0, DynamicShaderMID);
	}

	if (UMaterialInstanceDynamic* PlasmaMID = AccretionMHDInstances->CreateDynamicMaterialInstance(0))
	{
		PlasmaMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.52f, 0.14f));
	}

	RestartBinaryMerger();

	Swarm.SetNum(FMath::Clamp(RelativisticSwarmCount, 16, 512));
	AccretionMHDInstances->ClearInstances();
	for (int32 i = 0; i < Swarm.Num(); ++i)
	{
		RespawnSwarmParticle(i);
		AccretionMHDInstances->AddInstance(FTransform(FQuat::Identity, GetActorLocation(), FVector(0.08f)), true);
	}
}

float ADFAetherSingularity::ComputeKerrISCO() const
{
	const double AbsA = FMath::Min(0.999, FMath::Abs(static_cast<double>(KerrSpin)));
	const double Z1 = 1.0 + FMath::Pow(1.0 - AbsA * AbsA, 1.0 / 3.0) *
		(FMath::Pow(1.0 + AbsA, 1.0 / 3.0) + FMath::Pow(1.0 - AbsA, 1.0 / 3.0));
	const double Z2 = FMath::Sqrt(3.0 * AbsA * AbsA + Z1 * Z1);
	const double Sign = (KerrSpin >= 0.0f) ? -1.0 : 1.0;
	return static_cast<float>(3.0 + Z2 + Sign * FMath::Sqrt(FMath::Max(0.0, (3.0 - Z1) * (3.0 + Z1 + 2.0 * Z2))));
}

void ADFAetherSingularity::RestartBinaryMerger()
{
	BinarySeparationM = 8.8f;
	OrbitalPhaseRad = 0.0f;
	bHasMerged = false;
	RingdownElapsed = 0.0f;
	RingdownGlow = 0.0f;
}

void ADFAetherSingularity::RespawnSwarmParticle(int32 Index)
{
	const double Isco = FMath::Max(2.2, static_cast<double>(ComputeKerrISCO()));
	const double R0 = FMath::FRandRange(static_cast<float>(Isco * 1.15), 16.5f);
	const double Phi = FMath::FRandRange(0.0f, TWO_PI);
	const double ZJitter = FMath::FRandRange(-0.35f, 0.35f);

	FDFAetherRelativisticParticle& P = Swarm[Index];
	P.Pos = FVector3d(R0 * FMath::Cos(Phi), R0 * FMath::Sin(Phi), ZJitter);

	// Relativistic quasi-Keplerian orbital velocity in XY equatorial plane (Z-up in UE world coordinates)
	const double SpinSign = (KerrSpin >= 0.0f) ? 1.0 : -1.0;
	const double VMag = 1.0 / FMath::Sqrt(FMath::Max(0.75, R0 - 1.35)) * FMath::FRandRange(0.94f, 1.05f);
	P.Vel = FVector3d(-SpinSign * FMath::Sin(Phi) * VMag, SpinSign * FMath::Cos(Phi) * VMag, FMath::FRandRange(-0.02f, 0.02f));
	P.MagneticPitch = FMath::FRandRange(-1.0f, 1.0f);
	P.bAlive = true;
}

void ADFAetherSingularity::StepBinaryInspiralMerger(float Dt)
{
	const float SpinClamped = FMath::Clamp(KerrSpin, -0.98f, 0.98f);
	const float RPlusBase = 1.0f + FMath::Sqrt(FMath::Max(0.0f, 1.0f - SpinClamped * SpinClamped));

	if (!bBinaryMergerMode)
	{
		Mass1 = 1.0f;
		Mass2 = 0.0f;
		BH1LocalM = FVector3d::ZeroVector;
		BH2LocalM = FVector3d::ZeroVector;
		CurrentHPlus = 0.0f;
		CurrentHCross = 0.0f;
		RingdownGlow = 0.0f;
		return;
	}

	const float Q = FMath::Clamp(MassRatioQ, 0.25f, 1.0f);
	const float M1 = 1.0f / (1.0f + Q);
	const float M2 = Q / (1.0f + Q);
	const float Eta = M1 * M2;
	const float RTouch = 1.06f * RPlusBase;

	if (!bHasMerged)
	{
		constexpr int32 SubSteps = 8;
		const float H = Dt / static_cast<float>(SubSteps);
		for (int32 i = 0; i < SubSteps; ++i)
		{
			const float A = FMath::Max(BinarySeparationM, RTouch);
			const float Omega = 1.0f / (FMath::Pow(A, 1.5f) + 0.28f);
			OrbitalPhaseRad += Omega * H * 3.2f;
			// Peters-Mathews quadrupole gravitational radiation orbital decay: da/dt ~ -eta / a^3
			const float Da = -4.2f * GravitationalWaveDecayRate * Eta / FMath::Max(A * A * A * 0.14f, 0.18f);
			BinarySeparationM += Da * H;

			if (BinarySeparationM <= RTouch)
			{
				bHasMerged = true;
				RingdownElapsed = 0.0f;
				RingdownGlow = 1.0f;

				// Deliver gravitational-wave coalescence tremor to player turret!
				if (ADFTurretPawn* Gun = Cast<ADFTurretPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
				{
					const float Dist = FVector::Dist(GetActorLocation(), Gun->GetActorLocation());
					Gun->AddBlastTremor(1.35f / (1.0f + Dist / 2200.0f));
				}
				break;
			}
		}

		Mass1 = M1;
		Mass2 = M2;
		const double C = FMath::Cos(OrbitalPhaseRad);
		const double S = FMath::Sin(OrbitalPhaseRad);
		BH1LocalM = FVector3d(M2 * BinarySeparationM * C, M2 * BinarySeparationM * S, 0.0);
		BH2LocalM = FVector3d(-M1 * BinarySeparationM * C, -M1 * BinarySeparationM * S, 0.0);

		const float Amp = (4.0f * Eta) / FMath::Max(BinarySeparationM, 1.0f);
		CurrentHPlus = Amp * FMath::Cos(2.0f * OrbitalPhaseRad);
		CurrentHCross = Amp * FMath::Sin(2.0f * OrbitalPhaseRad);
	}
	else
	{
		// Quasi-Normal Mode (l=2, m=2) damped Kerr remnant ringdown
		RingdownElapsed += Dt;
		const float Decay = FMath::Exp(-RingdownElapsed * 2.4f);
		RingdownGlow = FMath::Exp(-RingdownElapsed * 1.8f);
		BinarySeparationM = RTouch * Decay;

		const double C = FMath::Cos(OrbitalPhaseRad + RingdownElapsed * 9.5f);
		const double S = FMath::Sin(OrbitalPhaseRad + RingdownElapsed * 9.5f);
		BH1LocalM = FVector3d(M2 * BinarySeparationM * C, M2 * BinarySeparationM * S, 0.0);
		BH2LocalM = FVector3d(-M1 * BinarySeparationM * C, -M1 * BinarySeparationM * S, 0.0);

		if (RingdownElapsed > 0.45f)
		{
			Mass1 = 1.0f - 0.18f * Eta;
			Mass2 = 0.0f;
			BH1LocalM = FVector3d::ZeroVector;
		}

		const float PeakAmp = (4.0f * Eta) / FMath::Max(RTouch, 0.9f);
		CurrentHPlus = PeakAmp * Decay * FMath::Cos(2.0f * OrbitalPhaseRad + 11.5f * RingdownElapsed);
		CurrentHCross = PeakAmp * Decay * FMath::Sin(2.0f * OrbitalPhaseRad + 11.5f * RingdownElapsed);

		if (bAutoCycleMerger && RingdownElapsed > 3.5f)
		{
			RestartBinaryMerger();
		}
	}
}

void ADFAetherSingularity::StepRK4GeodesicSwarm(float Dt)
{
	const double Spin = FMath::Clamp(static_cast<double>(KerrSpin), -0.98, 0.98);
	const double RPlus = 1.0 + FMath::Sqrt(FMath::Max(0.0, 1.0 - Spin * Spin));
	const bool bTwoCenters = bBinaryMergerMode && (Mass2 > 0.005f);

	auto EvalBodyAccel = [Spin](const FVector3d& P, const FVector3d& V, const FVector3d& Center, double BodyMass) -> FVector3d
	{
		const FVector3d D = P - Center;
		const double R2 = D.SizeSquared();
		const double R = FMath::Sqrt(R2);
		const double R3 = FMath::Max(R2 * R, 1e-3);
		const double R5 = FMath::Max(R3 * R2, 1e-3);
		const FVector3d L = FVector3d::CrossProduct(D, V);
		const double L2 = L.SizeSquared();

		// Exact Schwarzschild 1/r^2 + Einstein 3ML^2/r^4 perihelion-precession term + Kerr frame dragging
		const double GRCoef = -BodyMass / R3 - BodyMass * (3.0 * L2 - 1.5 * Spin * L.Z * FMath::Sqrt(L2 + 1e-6)) / R5;
		const double FD = (2.0 * BodyMass * Spin) / FMath::Max(R3 + Spin * Spin * R + 0.25, 0.2);
		return FVector3d(GRCoef * D.X - FD * V.Y, GRCoef * D.Y + FD * V.X, GRCoef * D.Z);
	};

	auto TotalAccel = [&](const FVector3d& P, const FVector3d& V, float MagPitch) -> FVector3d
	{
		FVector3d Acc = bTwoCenters
			? (EvalBodyAccel(P, V, BH1LocalM, Mass1) + EvalBodyAccel(P, V, BH2LocalM, Mass2))
			: EvalBodyAccel(P, V, FVector3d::ZeroVector, 1.0);

		// Coupled MHD Lorentz force (J x B) driving Alfvénic helical confinement & polar astrophysical jets
		if (MHDMagneticCoupling > 0.01f)
		{
			const double Rxy = FMath::Sqrt(P.X * P.X + P.Y * P.Y + 0.15);
			const FVector3d BField(-P.Y / (Rxy * Rxy) * 0.35, P.X / (Rxy * Rxy) * 0.35, 0.55 / (1.0 + 0.12 * Rxy * Rxy));
			const FVector3d Lorentz = FVector3d::CrossProduct(V, BField) * (static_cast<double>(MHDMagneticCoupling) * 0.22);
			Acc += Lorentz;
			if (Rxy < 2.6 * RPlus && FMath::Abs(MagPitch) > 0.72f)
			{
				// Blandford-Znajek relativistic polar MHD jet ejection along spin axis (+-Z)
				Acc.Z += FMath::Sign(MagPitch) * static_cast<double>(MHDMagneticCoupling) * 0.48 / (1.0 + 0.08 * P.Z * P.Z);
			}
		}
		return Acc;
	};

	constexpr int32 SubSteps = 6;
	const double H = (static_cast<double>(Dt) * 3.2) / static_cast<double>(SubSteps);
	const FVector ActorOrigin = GetActorLocation();
	const FQuat ActorRot = GetActorQuat();

	for (int32 idx = 0; idx < Swarm.Num(); ++idx)
	{
		FDFAetherRelativisticParticle& P = Swarm[idx];
		for (int32 s = 0; s < SubSteps; ++s)
		{
			const double D1 = (P.Pos - BH1LocalM).Size();
			const double D2 = bTwoCenters ? (P.Pos - BH2LocalM).Size() : 1e5;
			if (D1 <= Mass1 * RPlus * 1.05 || D2 <= Mass2 * RPlus * 1.05 || P.Pos.Size() > 34.0)
			{
				RespawnSwarmParticle(idx);
				break;
			}

			const FVector3d A1 = TotalAccel(P.Pos, P.Vel, P.MagneticPitch);
			const FVector3d P2 = P.Pos + 0.5 * H * P.Vel;
			const FVector3d V2 = P.Vel + 0.5 * H * A1;

			const FVector3d A2 = TotalAccel(P2, V2, P.MagneticPitch);
			const FVector3d P3 = P.Pos + 0.5 * H * V2;
			const FVector3d V3 = P.Vel + 0.5 * H * A2;

			const FVector3d A3 = TotalAccel(P3, V3, P.MagneticPitch);
			const FVector3d P4 = P.Pos + H * V3;
			const FVector3d V4 = P.Vel + H * A3;

			const FVector3d A4 = TotalAccel(P4, V4, P.MagneticPitch);

			P.Pos += (H / 6.0) * (P.Vel + 2.0 * V2 + 2.0 * V3 + V4);
			P.Vel += (H / 6.0) * (A1 + 2.0 * A2 + 2.0 * A3 + A4);
		}

		const FVector LocalCm = FVector(P.Pos) * GravitationalRadiusCm;
		const FVector WorldPos = ActorOrigin + ActorRot.RotateVector(LocalCm);
		const FVector VelDir = ActorRot.RotateVector(FVector(P.Vel).GetSafeNormal(1e-4f, FVector::ForwardVector));
		const float SpeedStretch = FMath::Clamp(static_cast<float>(P.Vel.Size()) * 0.28f, 0.06f, 0.36f);
		const FTransform InstanceXf(VelDir.ToOrientationQuat(), WorldPos, FVector(SpeedStretch, 0.055f, 0.055f));
		AccretionMHDInstances->UpdateInstanceTransform(idx, InstanceXf, true, idx == Swarm.Num() - 1, true);
	}
}

void ADFAetherSingularity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float ClampedDt = FMath::Min(DeltaSeconds, 0.05f);
	SimTimeSec += ClampedDt;

	StepBinaryInspiralMerger(ClampedDt);
	StepRK4GeodesicSwarm(ClampedDt);

	// Update horizon visual spheres & dynamic shader uniforms
	const float RPlusBase = 1.0f + FMath::Sqrt(FMath::Max(0.0f, 1.0f - KerrSpin * KerrSpin));
	const float SphereDiameterToScale = (2.0f * GravitationalRadiusCm) / 100.0f; // UE BasicShapes/Sphere is 100cm diameter

	HorizonPrimaryMesh->SetRelativeLocation(FVector(BH1LocalM) * GravitationalRadiusCm);
	HorizonPrimaryMesh->SetRelativeScale3D(FVector(FMath::Max(0.05f, Mass1 * RPlusBase * SphereDiameterToScale)));

	if (bBinaryMergerMode && Mass2 > 0.005f)
	{
		HorizonSecondaryMesh->SetVisibility(true);
		HorizonSecondaryMesh->SetRelativeLocation(FVector(BH2LocalM) * GravitationalRadiusCm);
		HorizonSecondaryMesh->SetRelativeScale3D(FVector(FMath::Max(0.05f, Mass2 * RPlusBase * SphereDiameterToScale)));
	}
	else
	{
		HorizonSecondaryMesh->SetVisibility(false);
	}

	MergerRadiationLight->SetIntensity(95000.0f + 165000.0f * RingdownGlow + 40000.0f * FMath::Abs(CurrentHPlus));

	if (DynamicShaderMID)
	{
		// Feed exact shader parameters matching Shaders/AetherRelativisticMHD.ush (converting UE Z-up to shader Y-up)
		DynamicShaderMID->SetVectorParameterValue(TEXT("BH1PosMass"),
			FLinearColor(static_cast<float>(BH1LocalM.X), static_cast<float>(BH1LocalM.Z), static_cast<float>(BH1LocalM.Y), Mass1));
		DynamicShaderMID->SetVectorParameterValue(TEXT("BH2PosMass"),
			FLinearColor(static_cast<float>(BH2LocalM.X), static_cast<float>(BH2LocalM.Z), static_cast<float>(BH2LocalM.Y), Mass2));
		DynamicShaderMID->SetVectorParameterValue(TEXT("SpinAndGW"),
			FLinearColor(KerrSpin, CurrentHPlus, OrbitalPhaseRad, RingdownGlow));
		DynamicShaderMID->SetScalarParameterValue(TEXT("TimeSec"), SimTimeSec);
	}
}

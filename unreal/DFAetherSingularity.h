// Copyright KillingMachine / AETHER-X Physics Lab.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DFAetherSingularity.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

USTRUCT()
struct FDFAetherRelativisticParticle
{
	GENERATED_BODY()

	// Position and 4-velocity spatial components in dimensionless gravitational radii (G = c = M = 1)
	FVector3d Pos = FVector3d::ZeroVector;
	FVector3d Vel = FVector3d::ZeroVector;
	float MagneticPitch = 0.0f;
	bool bAlive = true;
};

/**
 * Real-time General Relativistic Binary Black Hole Merger, Gravitational-Wave Emitter,
 * and MHD Accretion Swarm Actor ported from the AETHER-X GPU Super-Simulator.
 * Place directly into any KillingMachine level or spawn dynamically at runtime.
 */
UCLASS(Blueprintable)
class KILLINGMACHINE_API ADFAetherSingularity : public AActor
{
	GENERATED_BODY()

public:
	ADFAetherSingularity();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Restart the Post-Newtonian binary black hole inspiral -> merger -> QNM ringdown cycle. */
	UFUNCTION(BlueprintCallable, Category = "Aether|Relativity")
	void RestartBinaryMerger();

	/** Exact Bardeen-Press-Teukolsky Kerr ISCO radius in units of total mass M. */
	UFUNCTION(BlueprintPure, Category = "Aether|Relativity")
	float ComputeKerrISCO() const;

	/** Current LIGO quadrupole gravitational-wave strain polarizations (X = h_+, Y = h_x). */
	UFUNCTION(BlueprintPure, Category = "Aether|Relativity")
	FVector2D GetGravitationalWaveStrain() const { return FVector2D(CurrentHPlus, CurrentHCross); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity", meta = (ClampMin = "-0.98", ClampMax = "0.98"))
	float KerrSpin = 0.82f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity")
	bool bBinaryMergerMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity", meta = (ClampMin = "0.25", ClampMax = "1.0"))
	float MassRatioQ = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity", meta = (ClampMin = "0.2", ClampMax = "4.0"))
	float GravitationalWaveDecayRate = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity")
	bool bAutoCycleMerger = true;

	/** World-space scale in Unreal centimeters per gravitational radius (G*M/c^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Relativity", meta = (ClampMin = "10.0", ClampMax = "2000.0"))
	float GravitationalRadiusCm = 55.0f;

	/** Alfvénic MHD Lorentz force coupling driving helical polar plasma jets & flux tubes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|MHD", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float MHDMagneticCoupling = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|MHD", meta = (ClampMin = "16", ClampMax = "512"))
	int32 RelativisticSwarmCount = 140;

	/** Optional custom raymarching material using Shaders/AetherRelativisticMHD.ush. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aether|Rendering")
	TObjectPtr<UMaterialInterface> SingularityShaderMaterial;

private:
	void StepBinaryInspiralMerger(float Dt);
	void StepRK4GeodesicSwarm(float Dt);
	void RespawnSwarmParticle(int32 Index);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HorizonPrimaryMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HorizonSecondaryMesh;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> AccretionMHDInstances;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> MergerRadiationLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicShaderMID;

	TArray<FDFAetherRelativisticParticle> Swarm;

	float BinarySeparationM = 8.8f;
	float OrbitalPhaseRad = 0.0f;
	bool bHasMerged = false;
	float RingdownElapsed = 0.0f;
	float RingdownGlow = 0.0f;

	FVector3d BH1LocalM = FVector3d::ZeroVector;
	FVector3d BH2LocalM = FVector3d::ZeroVector;
	float Mass1 = 0.54f;
	float Mass2 = 0.46f;

	float CurrentHPlus = 0.0f;
	float CurrentHCross = 0.0f;
	float SimTimeSec = 0.0f;
};

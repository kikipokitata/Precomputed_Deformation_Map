// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PDMVertexHelper.generated.h"

class USkeletalMeshComponent;

/**
 * Blueprint helper for PDM (Precomputed Deformation Map) computation.
 */
UCLASS()
class UPDMVertexHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns array of vertex positions in component-local space, after current skinning. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Vertex Data")
	static bool GetSkinnedVertexPositions(
		USkeletalMeshComponent* MeshComponent,
		TArray<FVector>& OutPositions);

	/** Returns array of vertex positions in REST POSE (undeformed). */
	UFUNCTION(BlueprintCallable, Category = "PDM|Vertex Data")
	static bool GetRestPoseVertexPositions(
		USkeletalMeshComponent* MeshComponent,
		TArray<FVector>& OutPositions);

	/** Computes k_area for all triangles and aggregates max into KPDM in a single C++ pass. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Computation")
	static bool ComputeAndAggregateKPDM(
		const TArray<FVector>& RestPositions,
		const TArray<FVector>& CurrentPositions,
		const TArray<int32>& TriangleIndices,
		const TArray<float>& KPDMIn,
		TArray<float>& KPDMOut);

	/** Sets animation playback position and forces pose update.
	 *  Use this before GetSkinnedVertexPositions to sample a specific moment of animation. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Animation")
	static bool SetAnimationTime(
		USkeletalMeshComponent* MeshComponent,
		float Time);

	/** Returns triangle indices for LOD 0. Each triangle = 3 consecutive indices. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Vertex Data")
	static bool GetTriangleIndices(
		USkeletalMeshComponent* MeshComponent,
		TArray<int32>& OutIndices);

	/** Returns UV coordinates for LOD 0 vertices on the specified UV channel. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Vertex Data")
	static bool GetVertexUVs(
		USkeletalMeshComponent* MeshComponent,
		int32 UVChannel,
		TArray<FVector2D>& OutUVs);

	/** Computes the entire PDM pipeline in C++: samples animation, computes k_area per triangle,
	 *  aggregates max, converts to per-vertex, and outputs LinearColor array ready for Set Vertex Color Override. */
	UFUNCTION(BlueprintCallable, Category = "PDM|Computation")
	static bool ComputeFullPDM(
		USkeletalMeshComponent* MeshComponent,
		int32 NumSamples,
		float AnimationLength,
		float MaxExpectedKPDM,
		int32 SmoothingIterations,
		TArray<FLinearColor>& OutVertexColors,
		float& OutMaxKPDM);
};
#include "PDMVertexHelper.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

bool UPDMVertexHelper::GetSkinnedVertexPositions(
	USkeletalMeshComponent* MeshComponent,
	TArray<FVector>& OutPositions)
{
	OutPositions.Reset();

	if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	FSkeletalMeshRenderData* RenderData =
		MeshComponent->GetSkeletalMeshAsset()->GetResourceForRendering();
	if (!RenderData || RenderData->LODRenderData.Num() == 0)
	{
		return false;
	}

	MeshComponent->TickAnimation(0.0f, false);
	MeshComponent->RefreshBoneTransforms();
	MeshComponent->FinalizeBoneTransform();

	const FSkeletalMeshLODRenderData& LODData = RenderData->LODRenderData[0];
	const FSkinWeightVertexBuffer& SkinWeightBuffer = *LODData.GetSkinWeightVertexBuffer();

	const TArray<FTransform>& ComponentSpaceTransforms = MeshComponent->GetComponentSpaceTransforms();
	const TArray<FMatrix44f>& RefBasesInvMatrix = MeshComponent->GetSkeletalMeshAsset()->GetRefBasesInvMatrix();

	const int32 NumBones = ComponentSpaceTransforms.Num();
	TArray<FMatrix44f> CachedRefToLocals;
	CachedRefToLocals.Reserve(NumBones);

	for (int32 BoneIdx = 0; BoneIdx < NumBones; ++BoneIdx)
	{
		const FMatrix44f CurrentMatrix = FMatrix44f(ComponentSpaceTransforms[BoneIdx].ToMatrixWithScale());

		FMatrix44f RefToLocal;
		if (BoneIdx < RefBasesInvMatrix.Num())
		{
			RefToLocal = RefBasesInvMatrix[BoneIdx] * CurrentMatrix;
		}
		else
		{
			RefToLocal = CurrentMatrix;
		}

		CachedRefToLocals.Add(RefToLocal);
	}

	TArray<FVector3f> Positions3f;
	USkeletalMeshComponent::ComputeSkinnedPositions(
		MeshComponent,
		Positions3f,
		CachedRefToLocals,
		LODData,
		SkinWeightBuffer);

	OutPositions.Reserve(Positions3f.Num());
	for (const FVector3f& P : Positions3f)
	{
		OutPositions.Add(FVector(P));
	}

	return OutPositions.Num() > 0;
}

bool UPDMVertexHelper::GetTriangleIndices(
	USkeletalMeshComponent* MeshComponent,
	TArray<int32>& OutIndices)
{
	OutIndices.Reset();

	if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	FSkeletalMeshRenderData* RenderData =
		MeshComponent->GetSkeletalMeshAsset()->GetResourceForRendering();
	if (!RenderData || RenderData->LODRenderData.Num() == 0)
	{
		return false;
	}

	const FSkeletalMeshLODRenderData& LODData = RenderData->LODRenderData[0];

	TArray<uint32> Indices;
	LODData.MultiSizeIndexContainer.GetIndexBuffer(Indices);

	OutIndices.Reserve(Indices.Num());
	for (uint32 Idx : Indices)
	{
		OutIndices.Add(static_cast<int32>(Idx));
	}

	return OutIndices.Num() > 0;
}

bool UPDMVertexHelper::GetVertexUVs(
	USkeletalMeshComponent* MeshComponent,
	int32 UVChannel,
	TArray<FVector2D>& OutUVs)
{
	OutUVs.Reset();

	if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	FSkeletalMeshRenderData* RenderData =
		MeshComponent->GetSkeletalMeshAsset()->GetResourceForRendering();
	if (!RenderData || RenderData->LODRenderData.Num() == 0)
	{
		return false;
	}

	const FSkeletalMeshLODRenderData& LODData = RenderData->LODRenderData[0];
	const FStaticMeshVertexBuffer& UVBuffer =
		LODData.StaticVertexBuffers.StaticMeshVertexBuffer;

	const int32 NumVertices = static_cast<int32>(UVBuffer.GetNumVertices());
	const int32 NumUVChannels = static_cast<int32>(UVBuffer.GetNumTexCoords());

	if (UVChannel < 0 || UVChannel >= NumUVChannels)
	{
		return false;
	}

	OutUVs.Reserve(NumVertices);
	for (int32 i = 0; i < NumVertices; ++i)
	{
		const FVector2f UV = UVBuffer.GetVertexUV(i, UVChannel);
		OutUVs.Add(FVector2D(UV));
	}

	return OutUVs.Num() > 0;
}

bool UPDMVertexHelper::GetRestPoseVertexPositions(
	USkeletalMeshComponent* MeshComponent,
	TArray<FVector>& OutPositions)
{
	OutPositions.Reset();

	if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	FSkeletalMeshRenderData* RenderData =
		MeshComponent->GetSkeletalMeshAsset()->GetResourceForRendering();
	if (!RenderData || RenderData->LODRenderData.Num() == 0)
	{
		return false;
	}

	const FSkeletalMeshLODRenderData& LODData = RenderData->LODRenderData[0];
	const FPositionVertexBuffer& PositionBuffer =
		LODData.StaticVertexBuffers.PositionVertexBuffer;

	const int32 NumVertices = static_cast<int32>(PositionBuffer.GetNumVertices());

	OutPositions.Reserve(NumVertices);
	for (int32 i = 0; i < NumVertices; ++i)
	{
		const FVector3f Pos = PositionBuffer.VertexPosition(i);
		OutPositions.Add(FVector(Pos));
	}

	return OutPositions.Num() > 0;
}

bool UPDMVertexHelper::SetAnimationTime(
	USkeletalMeshComponent* MeshComponent,
	float Time)
{
	if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	MeshComponent->bPauseAnims = true;

	MeshComponent->SetPosition(Time, false);

	MeshComponent->TickAnimation(0.0f, false);
	MeshComponent->RefreshBoneTransforms();
	MeshComponent->FinalizeBoneTransform();

	return true;
}

bool UPDMVertexHelper::ComputeAndAggregateKPDM(
	const TArray<FVector>& RestPositions,
	const TArray<FVector>& CurrentPositions,
	const TArray<int32>& TriangleIndices,
	const TArray<float>& KPDMIn,
	TArray<float>& KPDMOut)
{
	if (TriangleIndices.Num() % 3 != 0)
	{
		return false;
	}

	const int32 NumTriangles = TriangleIndices.Num() / 3;
	const int32 NumRestVerts = RestPositions.Num();
	const int32 NumCurrentVerts = CurrentPositions.Num();

	KPDMOut = KPDMIn;
	if (KPDMOut.Num() != NumTriangles)
	{
		KPDMOut.SetNumZeroed(NumTriangles);
	}

	for (int32 Tri = 0; Tri < NumTriangles; ++Tri)
	{
		const int32 i0 = TriangleIndices[Tri * 3 + 0];
		const int32 i1 = TriangleIndices[Tri * 3 + 1];
		const int32 i2 = TriangleIndices[Tri * 3 + 2];

		if (i0 < 0 || i0 >= NumRestVerts || i1 < 0 || i1 >= NumRestVerts || i2 < 0 || i2 >= NumRestVerts)
		{
			continue;
		}
		if (i0 >= NumCurrentVerts || i1 >= NumCurrentVerts || i2 >= NumCurrentVerts)
		{
			continue;
		}

		const FVector E1Rest = RestPositions[i1] - RestPositions[i0];
		const FVector E2Rest = RestPositions[i2] - RestPositions[i0];
		const float AreaRest = FVector::CrossProduct(E1Rest, E2Rest).Size() * 0.5f;

		if (AreaRest < 0.0001f)
		{
			continue;
		}

		const FVector E1Cur = CurrentPositions[i1] - CurrentPositions[i0];
		const FVector E2Cur = CurrentPositions[i2] - CurrentPositions[i0];
		const float AreaCur = FVector::CrossProduct(E1Cur, E2Cur).Size() * 0.5f;

		const float KArea = AreaCur / AreaRest;

		if (KArea > KPDMOut[Tri])
		{
			KPDMOut[Tri] = KArea;
		}
	}

	return true;
}
bool UPDMVertexHelper::ComputeFullPDM(
	USkeletalMeshComponent* MeshComponent,
	int32 NumSamples,
	float AnimationLength,
	float MaxExpectedKPDM,
	int32 SmoothingIterations,
	TArray<FLinearColor>& OutVertexColors,
	float& OutMaxKPDM)

{
	const double StartTime = FPlatformTime::Seconds();
	
	OutVertexColors.Reset();
	OutMaxKPDM = 0.0f;

	if (!MeshComponent || NumSamples < 1 || AnimationLength <= 0.0f || MaxExpectedKPDM <= 1.0f)
	{
		return false;
	}

	TArray<FVector> RestPositions;
	TArray<int32> TriangleIndices;
	if (!GetRestPoseVertexPositions(MeshComponent, RestPositions))
	{
		return false;
	}
	if (!GetTriangleIndices(MeshComponent, TriangleIndices))
	{
		return false;
	}
	if (TriangleIndices.Num() % 3 != 0)
	{
		return false;
	}

	const int32 NumVertices = RestPositions.Num();
	const int32 NumTriangles = TriangleIndices.Num() / 3;

	// Вычисление bounding box rest-pose позиций для нормализации в [0,1]
	FVector BBoxMin(FLT_MAX, FLT_MAX, FLT_MAX);
	FVector BBoxMax(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (const FVector& P : RestPositions)
	{
		BBoxMin.X = FMath::Min(BBoxMin.X, P.X);
		BBoxMin.Y = FMath::Min(BBoxMin.Y, P.Y);
		BBoxMin.Z = FMath::Min(BBoxMin.Z, P.Z);
		BBoxMax.X = FMath::Max(BBoxMax.X, P.X);
		BBoxMax.Y = FMath::Max(BBoxMax.Y, P.Y);
		BBoxMax.Z = FMath::Max(BBoxMax.Z, P.Z);
	}

	const FVector BBoxSize = BBoxMax - BBoxMin;
	const float UniformSize = FMath::Max(FMath::Max(BBoxSize.X, BBoxSize.Y), FMath::Max(BBoxSize.Z, 0.0001f));
	const float SizeY = FMath::Max(BBoxSize.Y, 0.0001f);


	UE_LOG(LogTemp, Warning, TEXT("PDM: BBox Min=(%.2f, %.2f, %.2f), Max=(%.2f, %.2f, %.2f)"),
		BBoxMin.X, BBoxMin.Y, BBoxMin.Z, BBoxMax.X, BBoxMax.Y, BBoxMax.Z);

	TArray<float> KPDM;
	KPDM.SetNumZeroed(NumTriangles);

	// Массив для хранения максимума k_area на каждом сэмпле (для эксперимента 2)
	TArray<float> MaxKPerSample;
	MaxKPerSample.SetNumZeroed(NumSamples);

	for (int32 Sample = 0; Sample < NumSamples; ++Sample)
	{
		const float Time = (NumSamples == 1)
			? 0.0f
			: (static_cast<float>(Sample) / static_cast<float>(NumSamples - 1)) * AnimationLength;

		SetAnimationTime(MeshComponent, Time);

		TArray<FVector> CurrentPositions;
		if (!GetSkinnedVertexPositions(MeshComponent, CurrentPositions))
		{
			continue;
		}
		if (CurrentPositions.Num() != NumVertices)
		{
			continue;
		}

		float MaxKThisSample = 0.0f;

		for (int32 Tri = 0; Tri < NumTriangles; ++Tri)
		{
			const int32 i0 = TriangleIndices[Tri * 3 + 0];
			const int32 i1 = TriangleIndices[Tri * 3 + 1];
			const int32 i2 = TriangleIndices[Tri * 3 + 2];

			if (i0 < 0 || i0 >= NumVertices || i1 < 0 || i1 >= NumVertices || i2 < 0 || i2 >= NumVertices)
			{
				continue;
			}

			const FVector E1Rest = RestPositions[i1] - RestPositions[i0];
			const FVector E2Rest = RestPositions[i2] - RestPositions[i0];
			const float AreaRest = FVector::CrossProduct(E1Rest, E2Rest).Size() * 0.5f;
			if (AreaRest < 0.0001f)
			{
				continue;
			}

			const FVector E1Cur = CurrentPositions[i1] - CurrentPositions[i0];
			const FVector E2Cur = CurrentPositions[i2] - CurrentPositions[i0];
			const float AreaCur = FVector::CrossProduct(E1Cur, E2Cur).Size() * 0.5f;

			const float KArea = AreaCur / AreaRest;
			if (KArea > KPDM[Tri])
			{
				KPDM[Tri] = KArea;
			}
			if (KArea > MaxKThisSample)
			{
				MaxKThisSample = KArea;
			}
		}

		MaxKPerSample[Sample] = MaxKThisSample;
	}

	// Логирование значений максимума k_area по всем сэмплам
	UE_LOG(LogTemp, Warning, TEXT("PDM: Max k_area per sample (time -> k):"));
	for (int32 Sample = 0; Sample < NumSamples; ++Sample)
	{
		const float Time = (NumSamples == 1)
			? 0.0f
			: (static_cast<float>(Sample) / static_cast<float>(NumSamples - 1)) * AnimationLength;
		UE_LOG(LogTemp, Warning, TEXT("  t=%.3f s -> k=%.3f"), Time, MaxKPerSample[Sample]);
	}

	TArray<float> KPDMPerVertex;
	KPDMPerVertex.SetNumZeroed(NumVertices);

	for (int32 Tri = 0; Tri < NumTriangles; ++Tri)
	{
		const int32 i0 = TriangleIndices[Tri * 3 + 0];
		const int32 i1 = TriangleIndices[Tri * 3 + 1];
		const int32 i2 = TriangleIndices[Tri * 3 + 2];
		const float K = KPDM[Tri];

		if (i0 >= 0 && i0 < NumVertices && K > KPDMPerVertex[i0]) KPDMPerVertex[i0] = K;
		if (i1 >= 0 && i1 < NumVertices && K > KPDMPerVertex[i1]) KPDMPerVertex[i1] = K;
		if (i2 >= 0 && i2 < NumVertices && K > KPDMPerVertex[i2]) KPDMPerVertex[i2] = K;

		if (K > OutMaxKPDM)
		{
			OutMaxKPDM = K;
		}
	}

	// Гистограмма распределения k_PDM по вершинам (для эксперимента 1)
	int32 Bin1 = 0;
	int32 Bin2 = 0;
	int32 Bin3 = 0;
	int32 Bin4 = 0;
	int32 Bin5 = 0;

	for (int32 V = 0; V < NumVertices; ++V)
	{
		const float K = KPDMPerVertex[V];
		if (K < 1.2f) Bin1++;
		else if (K < 1.5f) Bin2++;
		else if (K < 2.0f) Bin3++;
		else if (K < 3.0f) Bin4++;
		else Bin5++;
	}

	const float Total = static_cast<float>(NumVertices);
	UE_LOG(LogTemp, Warning, TEXT("PDM Histogram:"));
	UE_LOG(LogTemp, Warning, TEXT("  [1.0, 1.2): %d (%.1f%%)"), Bin1, 100.0f * Bin1 / Total);
	UE_LOG(LogTemp, Warning, TEXT("  [1.2, 1.5): %d (%.1f%%)"), Bin2, 100.0f * Bin2 / Total);
	UE_LOG(LogTemp, Warning, TEXT("  [1.5, 2.0): %d (%.1f%%)"), Bin3, 100.0f * Bin3 / Total);
	UE_LOG(LogTemp, Warning, TEXT("  [2.0, 3.0): %d (%.1f%%)"), Bin4, 100.0f * Bin4 / Total);
	UE_LOG(LogTemp, Warning, TEXT("  [3.0, +inf): %d (%.1f%%)"), Bin5, 100.0f * Bin5 / Total);


	// Сглаживание k_PDM по соседям вершин для устранения резких границ
	if (SmoothingIterations > 0)
	{
		TArray<TSet<int32>> Neighbors;
		Neighbors.SetNum(NumVertices);

		for (int32 Tri = 0; Tri < NumTriangles; ++Tri)
		{
			const int32 i0 = TriangleIndices[Tri * 3 + 0];
			const int32 i1 = TriangleIndices[Tri * 3 + 1];
			const int32 i2 = TriangleIndices[Tri * 3 + 2];

			if (i0 < 0 || i0 >= NumVertices || i1 < 0 || i1 >= NumVertices || i2 < 0 || i2 >= NumVertices)
			{
				continue;
			}

			Neighbors[i0].Add(i1); Neighbors[i0].Add(i2);
			Neighbors[i1].Add(i0); Neighbors[i1].Add(i2);
			Neighbors[i2].Add(i0); Neighbors[i2].Add(i1);
		}

		TArray<float> KPDMSmoothed;
		KPDMSmoothed.SetNumZeroed(NumVertices);

		for (int32 Iter = 0; Iter < SmoothingIterations; ++Iter)
		{
			for (int32 V = 0; V < NumVertices; ++V)
			{
				float Sum = KPDMPerVertex[V];
				int32 Count = 1;

				for (int32 NeighborIdx : Neighbors[V])
				{
					Sum += KPDMPerVertex[NeighborIdx];
					Count++;
				}

				KPDMSmoothed[V] = Sum / static_cast<float>(Count);
			}

			KPDMPerVertex = KPDMSmoothed;
		}

		UE_LOG(LogTemp, Warning, TEXT("PDM: Smoothing applied, %d iterations"), SmoothingIterations);
	}

	OutVertexColors.Reserve(NumVertices);
	const float NormDivisor = FMath::Max(MaxExpectedKPDM - 1.0f, 0.0001f);
	for (int32 V = 0; V < NumVertices; ++V)
	{
		const float NormK = FMath::Clamp((KPDMPerVertex[V] - 1.0f) / NormDivisor, 0.0f, 1.0f);
		const float NormX = FMath::Clamp((RestPositions[V].X - BBoxMin.X) / UniformSize, 0.0f, 1.0f);
		const float NormY = FMath::Clamp((RestPositions[V].Y - BBoxMin.Y) / UniformSize, 0.0f, 1.0f);
		const float NormZ = FMath::Clamp((RestPositions[V].Z - BBoxMin.Z) / UniformSize, 0.0f, 1.0f);
		OutVertexColors.Add(FLinearColor(NormK, NormX, NormZ, NormY));
	}

	const double EndTime = FPlatformTime::Seconds();
	const double ElapsedMs = (EndTime - StartTime) * 1000.0;

	UE_LOG(LogTemp, Warning, TEXT("PDM: ComputeFullPDM done. Verts=%d, Tris=%d, Samples=%d, MaxKPDM=%.3f"),
		NumVertices, NumTriangles, NumSamples, OutMaxKPDM);

	UE_LOG(LogTemp, Warning, TEXT("PDM: ComputeFullPDM took %.2f ms"), ElapsedMs);

	MeshComponent->bPauseAnims = false;

	return true;

}





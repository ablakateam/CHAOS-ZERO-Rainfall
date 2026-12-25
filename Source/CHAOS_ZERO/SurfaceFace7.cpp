#include "SurfaceFace7.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/Package.h"

namespace SurfaceBake7
{
struct FStamp
{
    float Scar = 0.f;
    float Water = 0.f;
    FVector2f Slope = FVector2f::ZeroVector;
};

// The radius is derived from the local UV density, in normalized UV space.
// Collect overlaps first. A densely sampled scar must darken only once.
static void Raster(TMap<int32,FStamp>& Marks, const TArray<FVector>& Samples, int N, bool Water)
{
    for (const FVector& S : Samples)
    {
        const double U = S.X * N - .5;
        const double V = S.Y * N - .5;
        const double Radius = FMath::Max(.87, S.Z*N);
        const int Span = FMath::CeilToInt(Radius*1.65);
        const int X0 = FMath::Max(0, FMath::FloorToInt(U)-Span);
        const int X1 = FMath::Min(N-1, FMath::CeilToInt(U)+Span);
        const int Y0 = FMath::Max(0, FMath::FloorToInt(V)-Span);
        const int Y1 = FMath::Min(N-1, FMath::CeilToInt(V)+Span);
        for (int Y=Y0; Y<=Y1; ++Y)
        for (int X=X0; X<=X1; ++X)
        {
            const FVector2f Offset(float((X-U)/Radius), float((Y-V)/(Water ? 1.38*Radius : Radius)));
            const float D = Offset.Size();
            if (D>=1.28f) continue;
            FStamp& Pixel = Marks.FindOrAdd(Y*N+X);
            if (Water)
            {
                const float Amount = 1.f-FMath::SmoothStep(.55f,1.28f,D);
                if (Amount>Pixel.Water)
                {
                    Pixel.Water = Amount;
                    Pixel.Slope = Offset*(.59f*Amount);
                }
            }
            else
            {
                const float Amount = 1.f-FMath::SmoothStep(.18f,1.28f,D);
                if (Amount>Pixel.Scar && Pixel.Water==0.f)
                {
                    Pixel.Scar = Amount;
                    Pixel.Slope = Offset*(-.24f*Amount);
                }
            }
        }
    }
}

}

int32 USurfaceFace7::AddSurface(UTexture2D* Texture,int32 Mode,const TArray<FVector>& Scar,
                                const TArray<FVector>& Drops)
{
    if (!IsRunningCommandlet() || !Texture || Mode<0 || Mode>2 || Scar.Num()!=113 || Drops.Num()!=185 ||
        !Texture->GetPathName().StartsWith(TEXT("/Game/Face7/Wet/"))) return 0;
    for (const auto* Points : {&Scar,&Drops})
        for (const FVector& S : *Points)
            if (S.ContainsNaN() || S.X<=0 || S.X>=1 || S.Y<=0 || S.Y>=1 || S.Z<=0 || S.Z>=.01) return 0;
    auto& Src = Texture->Source;
    const auto Format = Src.GetFormat();
    if (!Src.IsValid() || Src.GetSizeX()!=Src.GetSizeY() || Src.GetSizeX()<1024 || Src.GetSizeX()>4096 ||
        Src.GetNumLayers()!=1 || Src.GetNumBlocks()!=1 ||
        Format!=TSF_BGRA8)
    {
        UE_LOG(LogTemp,Error,TEXT("SurfaceFace7 unexpected map %s size=%d format=%d"),*Texture->GetName(),int(Src.GetSizeX()),int(Format));
        return 0;
    }
    Texture->PreEditChange(nullptr);
    int Touched = 0;
    for (int Level=0; Level<Src.GetNumMips(); ++Level)
    {
        const int N = int(Src.GetSizeX() >> Level);
        if (N<256) break;
        TMap<int32,SurfaceBake7::FStamp> Marks;
        SurfaceBake7::Raster(Marks,Scar,N,false);
        SurfaceBake7::Raster(Marks,Drops,N,true);
        auto* Data = reinterpret_cast<FColor*>(Src.LockMip(0,0,Level));
        if (!Data) return 0;
        for (const auto& Pair : Marks)
        {
            const auto& Spot = Pair.Value;
            FLinearColor C = Data[Pair.Key].ReinterpretAsLinear();
            if (Mode==0)
            {
                // Keep underlying freckles. Slightly darker healed margins.
                const float Intensity = Texture->SRGB ? .72f : 1.f;
                C.R *= 1.f-Intensity*(.14f*Spot.Scar+.03f*Spot.Water);
                C.G *= 1.f-Intensity*(.40f*Spot.Scar+.03f*Spot.Water);
                C.B *= 1.f-Intensity*(.34f*Spot.Scar+.03f*Spot.Water);
            }
            else if (Mode==1)
            {
                // The baked SRMF green channel controls roughness.
                C.G = FMath::Lerp(C.G,.14f,FMath::Max(Spot.Water,.42f*Spot.Scar));
            }
            else
            {
                // Perturb the existing tangent-space normals. Preserve pores
                // and the original animated normal maps at every expression.
                FVector3f Normal(2.f*C.R-1.f,2.f*C.G-1.f,2.f*C.B-1.f);
                Normal.X += Spot.Slope.X;
                Normal.Y += Spot.Slope.Y;
                Normal.Z = FMath::Max(.5f,Normal.Z);
                Normal.Normalize();
                C.R = .5f+.5f*Normal.X;
                C.G = .5f+.5f*Normal.Y;
                C.B = .5f+.5f*Normal.Z;
            }
            Data[Pair.Key] = C.ToFColor(false);
        }
        Src.UnlockMip(0,0,Level);
        if (Level==0) Touched = Marks.Num();
    }
    Texture->PostEditChange();
    Texture->MarkPackageDirty();
    return Touched;
}

// Barycentric root mask in the head shader UV atlas. The input is a list
// of triangles on the assembled scalp, each vertex storing U, V and coverage.
int32 USurfaceFace7::ShadeCrown(UTexture2D* Texture, const TArray<FVector>& Triangles)
{
    if (!IsRunningCommandlet() || !Texture || !Texture->GetPathName().StartsWith(TEXT("/Game/Face7/Crown/"))
        || !Texture->GetName().EndsWith(TEXT("_BC")) || Triangles.Num()%3 || Triangles.IsEmpty()) return 0;
    for (const FVector& S : Triangles)
        if (S.ContainsNaN() || S.X<0. || S.X>1. || S.Y<0. || S.Y>1. || S.Z<0. || S.Z>1.) return 0;
    auto& Src = Texture->Source;
    if (!Src.IsValid() || Src.GetSizeX()!=Src.GetSizeY() || Src.GetSizeX()<1024 || Src.GetSizeX()>4096 ||
        Src.GetNumLayers()!=1 || Src.GetNumBlocks()!=1 || Src.GetFormat()!=TSF_BGRA8) return 0;
    Texture->PreEditChange(nullptr);
    int Touched = 0;
    for (int Level=0; Level<Src.GetNumMips(); ++Level)
    {
        const int N = int(Src.GetSizeX() >> Level);
        if (N<256) break;
        TArray<uint8> Mask;
        Mask.SetNumZeroed(N*N);
        for (int I=0; I<Triangles.Num(); I+=3)
        {
            const FVector& A = Triangles[I];
            const FVector& B = Triangles[I+1];
            const FVector& C = Triangles[I+2];
            const double D = (B.Y-C.Y)*(A.X-C.X)+(C.X-B.X)*(A.Y-C.Y);
            if (FMath::Abs(D)<1.e-14) continue;
            const int X0 = FMath::Max(0,FMath::FloorToInt(FMath::Min3(A.X,B.X,C.X)*N-.5));
            const int X1 = FMath::Min(N-1,FMath::CeilToInt(FMath::Max3(A.X,B.X,C.X)*N-.5));
            const int Y0 = FMath::Max(0,FMath::FloorToInt(FMath::Min3(A.Y,B.Y,C.Y)*N-.5));
            const int Y1 = FMath::Min(N-1,FMath::CeilToInt(FMath::Max3(A.Y,B.Y,C.Y)*N-.5));
            for (int Y=Y0; Y<=Y1; ++Y)
            for (int X=X0; X<=X1; ++X)
            {
                const double U = (X+.5)/N-C.X;
                const double V = (Y+.5)/N-C.Y;
                const double P = ((B.Y-C.Y)*U+(C.X-B.X)*V)/D;
                const double Q = ((C.Y-A.Y)*U+(A.X-C.X)*V)/D;
                const double R = 1.-P-Q;
                if (FMath::Min3(P,Q,R)<-1.e-6) continue;
                const int Alpha = FMath::RoundToInt(255.*FMath::Clamp(P*A.Z+Q*B.Z+R*C.Z,0.,1.));
                Mask[Y*N+X] = FMath::Max(Mask[Y*N+X],uint8(Alpha));
            }
        }
        auto* Data = reinterpret_cast<FColor*>(Src.LockMip(0,0,Level));
        if (!Data) return 0;
        for (int I=0; I<Mask.Num(); ++I)
        {
            if (!Mask[I]) continue;
            const float K = float(Mask[I])/255.f;
            const uint8 Alpha = Data[I].A;
            FLinearColor Color = Texture->SRGB ? FLinearColor::FromSRGBColor(Data[I]) : Data[I].ReinterpretAsLinear();
            Color.R *= 1.f-.963f*K;
            Color.G *= 1.f-.948f*K;
            Color.B *= 1.f-.938f*K;
            Data[I] = Color.ToFColor(Texture->SRGB);
            Data[I].A = Alpha;
            if (Level==0) ++Touched;
        }
        Src.UnlockMip(0,0,Level);
    }
    Texture->PostEditChange();
    Texture->MarkPackageDirty();
    return Touched;
}

UStaticMesh* USurfaceFace7::MakeWisps(const TArray<FVector>& Control,int32 Steps)
{
    constexpr int Sides = 5;
    if (!IsRunningCommandlet() || Steps!=20 || Control.Num()!=34*Steps) return nullptr;
    const FString Asset = TEXT("/Game/Face7/Wet/Common/SM_WetFringe7");
    if (FPackageName::DoesPackageExist(Asset)) return nullptr;
    for (const auto& P : Control)
        if (P.ContainsNaN() || FMath::Abs(P.X)>9 || P.Y<1 || P.Y>15 || P.Z<151 || P.Z>174) return nullptr;
    FMeshDescription Mesh;
    FStaticMeshAttributes A(Mesh);
    A.Register();
    auto Positions = A.GetVertexPositions();
    auto UVs = A.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    auto Normals = A.GetVertexInstanceNormals();
    auto Tangents = A.GetVertexInstanceTangents();
    auto Signs = A.GetVertexInstanceBinormalSigns();
    auto Colors = A.GetVertexInstanceColors();
    const FPolygonGroupID Group = Mesh.CreatePolygonGroup();
    const FName Slot(TEXT("RainFringe"));
    A.GetPolygonGroupMaterialSlotNames()[Group] = Slot;

    for (int Strand=0; Strand<Control.Num()/Steps; ++Strand)
    {
        FVertexInstanceID Rings[2][Sides];
        const int Start = Strand*Steps;
        for (int I=0; I<Steps; ++I)
        {
            const double T = double(I)/(Steps-1);
            const double Radius = (.021+.004*(Strand%4))*(1.-.88*T*T);
            const FVector Axis = (Control[Start+FMath::Min(Steps-1,I+1)]-Control[Start+FMath::Max(0,I-1)]).GetSafeNormal();
            const FVector U = FVector::CrossProduct(Axis,FVector::RightVector).GetSafeNormal();
            const FVector V = FVector::CrossProduct(Axis,U);
            for (int Side=0; Side<Sides; ++Side)
            {
                const double Angle = 2.*UE_DOUBLE_PI*Side/Sides;
                const FVector Normal = FMath::Cos(Angle)*U+FMath::Sin(Angle)*V;
                const FVertexID Vertex = Mesh.CreateVertex();
                Positions[Vertex] = FVector3f(Control[Start+I]+Radius*Normal-FVector(0.,0.,163.5));
                const FVertexInstanceID Instance = Mesh.CreateVertexInstance(Vertex);
                Rings[I&1][Side] = Instance;
                Normals[Instance] = FVector3f(Normal);
                Tangents[Instance] = FVector3f(Axis);
                Signs[Instance] = 1.f;
                Colors[Instance] = FVector4f(1.f,1.f,1.f,1.f);
                UVs.Set(Instance,0,FVector2f(float(T),float(Side)/Sides));
            }
            if (I==0) continue;
            for (int Side=0; Side<Sides; ++Side)
            {
                const int Next = (Side+1)%Sides;
                const auto& Prev = Rings[(I-1)&1];
                const auto& Now = Rings[I&1];
                const FVertexInstanceID First[] = {Prev[Side],Now[Side],Prev[Next]};
                const FVertexInstanceID Second[] = {Prev[Next],Now[Side],Now[Next]};
                Mesh.CreateTriangle(Group,First);
                Mesh.CreateTriangle(Group,Second);
            }
        }
    }
    auto* Pkg = CreatePackage(*Asset);
    auto* Result = NewObject<UStaticMesh>(Pkg,TEXT("SM_WetFringe7"),RF_Public|RF_Standalone);
    Result->GetStaticMaterials().Add(FStaticMaterial(UMaterial::GetDefaultMaterial(MD_Surface),Slot,Slot));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bBuildSimpleCollision = false;
    Params.bUseHashAsGuid = true;
    if (!Result->BuildFromMeshDescriptions({&Mesh},Params)) return nullptr;
    UStaticMesh* Pending[] = {Result};
    FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
    FAssetRegistryModule::AssetCreated(Result);
    Result->MarkPackageDirty();
    return Result;
}
#endif

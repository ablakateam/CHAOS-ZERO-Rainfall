// Local to the editor asset builder. A real ribbed mesh, straight in bind
// space. Spline mesh deformation at runtime runs down the +X axis.
namespace FractureRod5
{
constexpr int32 Sides=10;
constexpr int32 Ribs=12;
constexpr int32 Rings=4*Ribs+2;
constexpr int32 Triangles=2*Sides*Rings;
constexpr TCHAR Slot[]=TEXT("Rebar");
constexpr TCHAR Stamp[]=TEXT("RainfallRebar5");
constexpr TCHAR Version[]=TEXT("1");

static bool Build(UStaticMesh& Mesh,UMaterial* Surface)
{
 FMeshDescription Description;
 FStaticMeshAttributes Attributes(Description);
 Attributes.Register();
 FMeshDescriptionBuilder Builder;
 Builder.SetMeshDescription(&Description);
 Builder.SetNumUVLayers(1);
 const FPolygonGroupID Group=Builder.AppendPolygonGroup(FName(Slot));
 struct FPoint{FVertexID Id;FVector Position;};
 TArray<FPoint> Skin;
 Skin.Reserve(Rings*Sides);
 for(int32 I=0;I<Rings;++I){
  for(int32 J=0;J<Sides;++J){
   const double Theta=2.*UE_DOUBLE_PI*double(J)/Sides;
   double Radius=.8;
   double X=I==0?0.:50.;
   if(I>0&&I<Rings-1){
    const int32 Rib=(I-1)/4;
    const int32 Band=(I-1)%4;
    constexpr double Steps[]={.32,.46,.55,.71};
    const double Slope=(Rib%2?.45:-.45)*FMath::Cos(Theta);
    X=(Rib+Steps[Band])*50./Ribs+Slope;
    if(Band==1||Band==2)Radius=.9;
   }
   const FVector P(X,Radius*FMath::Cos(Theta),Radius*FMath::Sin(Theta));
   Skin.Add(FPoint{Builder.AppendVertex(P),P});
  }
 }
 auto Tri=[&](const FPoint& A,const FPoint& B,const FPoint& C,
              FVector2D U,FVector2D V,FVector2D W,bool Cap){
  // UE's front face winding is clockwise.
  const FVector N=(C.Position-A.Position).Cross(B.Position-A.Position).GetSafeNormal();
  const FVector Axis=Cap?FVector::YAxisVector:FVector::XAxisVector;
  const FVector Tangent=(Axis-N*N.Dot(Axis)).GetSafeNormal();
  const float Sign=Cap?(N.X>0.?1.f:-1.f):-1.f;
  auto Corner=[&](const FPoint& P){
   auto Id=Builder.AppendInstance(P.Id);
   Builder.SetInstanceTangentSpace(Id,N,Tangent,Sign);
   Builder.SetInstanceColor(Id,FVector4f(1.f,1.f,1.f,1.f));
   return Id;
  };
  const auto T=Builder.AppendTriangle(Corner(A),Corner(B),Corner(C),Group);
  Builder.AppendUVTriangle(T,Builder.AppendUV(U,0),Builder.AppendUV(V,0),Builder.AppendUV(W,0),0);
 };
 for(int32 I=0;I<Rings-1;++I)for(int32 J=0;J<Sides;++J){
  const int32 K=(J+1)%Sides;
  const auto& A=Skin[I*Sides+J];
  const auto& B=Skin[(I+1)*Sides+J];
  const auto& C=Skin[(I+1)*Sides+K];
  const auto& D=Skin[I*Sides+K];
  // Split instances at the UV seam but keep all geometric vertices welded.
  const double V0=double(J)/Sides,V1=double(J+1)/Sides;
  const FVector2D U(A.Position.X/12.,V0),V(B.Position.X/12.,V0);
  const FVector2D W(C.Position.X/12.,V1),Z(D.Position.X/12.,V1);
  Tri(A,B,C,U,V,W,false);
  Tri(A,C,D,U,W,Z,false);
 }
 for(int32 Side=0;Side<2;++Side){
  const FVector P(Side?50.:0.,0.,0.);
  const FPoint Center{Builder.AppendVertex(P),P};
  const int32 Base=Side*(Rings-1)*Sides;
  for(int32 J=0;J<Sides;++J){
   const int32 K=(J+1)%Sides;
   const auto& A=Skin[Base+(Side?K:J)];
   const auto& B=Skin[Base+(Side?J:K)];
   const auto UV=[](const FVector& Q){return FVector2D(.5+Q.Y/2.,.5+Q.Z/2.);};
   Tri(Center,A,B,UV(P),UV(A.Position),UV(B.Position),true);
  }
 }
 if(Description.Triangles().Num()!=Triangles)return false;
 Mesh.GetNaniteSettings().bEnabled=false;
 Mesh.GetStaticMaterials().Emplace(Surface,FName(Slot),FName(Slot));
 UStaticMesh::FBuildMeshDescriptionsParams Params;
 Params.bBuildSimpleCollision=false;
 Params.bUseHashAsGuid=true;
 const TArray<const FMeshDescription*> LODs={&Description};
 if(!Mesh.BuildFromMeshDescriptions(LODs,Params))return false;
 FStaticMeshCompilingManager::Get().FinishCompilation({&Mesh});
 return true;
}
}

int32 UFractureAsset5::BakeRebar(UMaterial* Surface,bool VerifyOnly)
{
 using namespace FractureRod5;
 if(!IsRunningCommandlet()||!Surface||!Surface->GetUsageByFlag(MATUSAGE_SplineMesh)||
    Surface->GetPathName()!=TEXT("/Game/Zero/GC5/M_GC5_Rebar.M_GC5_Rebar"))return 0;
 const FString Path=TEXT("/Game/Zero/GC5/SM_GC5_Rebar");
 const FString ObjectPath=Path+TEXT(".SM_GC5_Rebar");
 const bool NewAsset=!FPackageName::DoesPackageExist(Path);
 UStaticMesh* Mesh=nullptr;
 if(NewAsset){
  if(VerifyOnly||FindObject<UObject>(nullptr,*ObjectPath))return 0;
  auto* Package=CreatePackage(*Path);
  Mesh=NewObject<UStaticMesh>(Package,TEXT("SM_GC5_Rebar"),RF_Public|RF_Standalone|RF_Transactional);
  if(!Mesh||!Build(*Mesh,Surface))return 0;
  Package->GetMetaData().SetValue(Mesh,Stamp,Version);
 }else{
  Mesh=LoadObject<UStaticMesh>(nullptr,*ObjectPath);
  if(!Mesh||Mesh->GetPathName()!=ObjectPath||
     Mesh->GetOutermost()->GetMetaData().GetValue(Mesh,Stamp)!=Version)return 0;
  FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
 }
 const auto* D=Mesh->GetMeshDescription(0);
 if(!D||D->Triangles().Num()!=Triangles||D->Vertices().Num()!=Rings*Sides+2||
    Mesh->GetStaticMaterials().Num()!=1||Mesh->GetMaterial(0)!=Surface||Mesh->GetNaniteSettings().bEnabled||
    !FMath::IsNearlyZero(Mesh->GetBoundingBox().Min.X,.001)||
    !FMath::IsNearlyEqual(Mesh->GetBoundingBox().Max.X,50.,.001))return 0;
 if(NewAsset){
  auto* Package=Mesh->GetOutermost();
  FAssetRegistryModule::AssetCreated(Mesh);
  Package->MarkPackageDirty();
  const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
  FSavePackageArgs Save;
  Save.TopLevelFlags=RF_Public|RF_Standalone;
  if(!UPackage::SavePackage(Package,Mesh,*File,Save)||!FPackageName::DoesPackageExist(Path))return 0;
 }
 return Triangles;
}

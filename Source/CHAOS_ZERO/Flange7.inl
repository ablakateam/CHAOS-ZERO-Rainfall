// Editor only. Keep the collision and material identities of each steel
// section. Each parent triangle contributes 64 surface triangles.
// This only changes broken girders, never the assembled bridge or concrete.
bool UJangaBake5::BuckleGirder7(UStaticMesh* Source,UStaticMesh* Copy,bool VerifyOnly)
{
 if(!IsRunningCommandlet()||!Source||!Copy||Source==Copy||Source->GetName()!=Copy->GetName())return false;
 const FString Cell=Source->GetName();
 const bool Creased=Copy->GetOutermost()->GetName()==FString(TEXT("/Game/Zero/Flange7B/"))+Cell;
 const int32 Index=Cell==TEXT("Cell379")?9:Cell==TEXT("Cell3710")?10:Cell==TEXT("Cell3711")?11:0;
 if(!Index||Source->GetOutermost()->GetName()!=FString(TEXT("/Game/Zero/Kit/"))+Cell||
    (!Creased&&Copy->GetOutermost()->GetName()!=FString(TEXT("/Game/Zero/Flange7/"))+Cell))return false;
 auto* Body=Source->GetBodySetup();
 auto* Other=Copy->GetBodySetup();
 if(!Body||!Other||Body==Other||!Body->AggGeom.GetElementCount()||
    Body->GetCollisionTraceFlag()==CTF_UseComplexAsSimple)return false;
 const FGuid Hull=Body->AggGeom.MakeDDCKey();
 if(Source->GetNumLODs()!=1||Copy->GetNumLODs()!=1||Source->GetStaticMaterials().Num()!=2||
    Copy->GetStaticMaterials().Num()!=2)return false;
 for(int32 I=0;I<2;++I){
  const auto& A=Source->GetStaticMaterials()[I];
  const auto& B=Copy->GetStaticMaterials()[I];
  if(A.MaterialSlotName!=B.MaterialSlotName||A.MaterialInterface!=B.MaterialInterface)return false;
 }
 constexpr int N=8;
 constexpr int Count=100*N*N;
 const FBox Original=Source->GetBoundingBox();
 const FMeshDescription* Input=Source->GetMeshDescription(0);
 FMeshDescription* Mesh=Copy->GetMeshDescription(0);
 if(!Input||!Mesh||Input==Mesh||Input->Triangles().Num()!=100||Input->PolygonGroups().Num()!=2||
    Mesh->Triangles().Num()!=(VerifyOnly?Count:100))return false;
 if(!VerifyOnly){
  FStaticMeshConstAttributes Before(*Input);
  const auto Positions=Before.GetVertexPositions();
  const auto Tex=Before.GetVertexInstanceUVs();
  if(Tex.GetNumChannels()==0)return false;
  Mesh->Empty();
  FStaticMeshAttributes After(*Mesh);
  After.Register();
  auto Points=After.GetVertexPositions();
  auto UVs=After.GetVertexInstanceUVs();
  UVs.SetNumChannels(Tex.GetNumChannels());
  for(const FPolygonGroupID Group:Input->PolygonGroups().GetElementIDs()){
   if(Mesh->CreatePolygonGroup()!=Group)return false;
   After.GetPolygonGroupMaterialSlotNames()[Group]=Before.GetPolygonGroupMaterialSlotNames()[Group];
  }
  auto Bend=[Index,Creased](FVector P){
   const double T=(Index-9)*2.09+.052*P.Z;
   const double RimX=FMath::SmoothStep(18.,42.,FMath::Abs(P.X));
   const double RimY=FMath::SmoothStep(21.,47.,FMath::Abs(P.Y));
   const double Flange=FMath::SmoothStep(30.,43.,FMath::Abs(P.Z));
   const double A=.5+.5*FMath::Sin(.152*P.Y+.072*P.X+T);
   const double B=.5+.5*FMath::Cos(.181*P.X-.061*P.Y-1.4*T);
   const double Cut=.5+.5*FMath::Sin(.274*P.X+.135*P.Y+.59*T);
   if(Creased){
    // Keep both faces that meet the web at local Z = +/-43. Folding the
    // outer skin alone avoids daylight through the separate cap meshes.
    const double Lip=FMath::Clamp((FMath::Abs(P.Z)-43.)/7.,0.,1.);
    const double Bias=1.29*(Index-9)+.72*FMath::Sign(P.Z);
    const double PhaseX=.084*P.X+.018*P.Y+Bias+.37*FMath::Sin(.061*P.X-.031*P.Y+.66*Bias);
    const double PhaseY=.079*P.Y-.026*P.X-1.16*Bias+.33*FMath::Cos(.046*P.Y+.021*P.X-.57*Bias);
    const double FoldX=1.-FMath::SmoothStep(.11,.97,FMath::Abs(FMath::Sin(PhaseX)));
    const double FoldY=1.-FMath::SmoothStep(.12,.98,FMath::Abs(FMath::Sin(PhaseY)));
    const double Kink=FMath::Max(RimY*FoldX,RimX*FoldY);
    const double Edge=Flange*(.43+.57*Lip);
    const FVector Offset(FMath::Sign(P.X)*Edge*RimX*(.10+.40*A+1.36*FoldY),
                         FMath::Sign(P.Y)*Edge*RimY*(.07+.35*B+2.46*FoldX),
                         FMath::Sign(P.Z)*Lip*FMath::Max(RimX,RimY)*(.04+.15*Cut+1.13*Kink));
    // Bound the gap to the unchanged simple hull for both actual sizes
    // in Collapse.cpp. The same mesh also serves smaller gallery pieces.
    const double MaxCm=FMath::Max((Offset*FVector(3.66,2.18,3.23)).Size(),
                                  (Offset*FVector(2.07,1.74,5.82)).Size());
    return FVector3f(P-Offset*(7.9/FMath::Max(7.9,MaxCm)));
   }
   P.X-=FMath::Sign(P.X)*Flange*RimX*(.20+.93*A+.53*B*Cut);
   P.Y-=FMath::Sign(P.Y)*Flange*RimY*(.11+.23*A+1.65*B*Cut);
   P.Z-=FMath::Sign(P.Z)*Flange*FMath::Max(RimX,RimY)*(.08+.59*A*B+.42*Cut);
   return FVector3f(P);
  };
  TMap<FIntVector,FVertexID> Weld;
  for(const FTriangleID Triangle:Input->Triangles().GetElementIDs()){
   const auto Corner=Input->GetTriangleVertexInstances(Triangle);
   const auto V=Input->GetTriangleVertices(Triangle);
   const FPolygonGroupID Group=Input->GetTrianglePolygonGroup(Triangle);
   const FVector Base[]={FVector(Positions[V[0]]),FVector(Positions[V[1]]),FVector(Positions[V[2]])};
   FVertexInstanceID Grid[N+1][N+1];
   for(int I=0;I<=N;++I)for(int J=0;J<=N-I;++J){
    const int K=N-I-J;
    const FVector P=(Base[0]*double(K)+Base[1]*double(I)+Base[2]*double(J))/double(N);
    const FIntVector Key(FMath::RoundToInt(P.X*1000.),FMath::RoundToInt(P.Y*1000.),FMath::RoundToInt(P.Z*1000.));
    FVertexID Vertex;
    if(const auto* Existing=Weld.Find(Key))Vertex=*Existing;
    else{
     Vertex=Mesh->CreateVertex();
     Weld.Add(Key,Vertex);
     Points[Vertex]=Bend(FVector(Key.X,Key.Y,Key.Z)*.001);
    }
    const auto Instance=Mesh->CreateVertexInstance(Vertex);
    Grid[I][J]=Instance;
    for(int32 Map=0;Map<Tex.GetNumChannels();++Map)
     UVs.Set(Instance,Map,(Tex.Get(Corner[0],Map)*float(K)+Tex.Get(Corner[1],Map)*float(I)+
                           Tex.Get(Corner[2],Map)*float(J))/float(N));
   }
   for(int I=0;I<N;++I)for(int J=0;J<N-I;++J){
    const FVertexInstanceID A[]={Grid[I][J],Grid[I+1][J],Grid[I][J+1]};
    Mesh->CreateTriangle(Group,A);
    if(I+J+1<N){
     const FVertexInstanceID B[]={Grid[I+1][J],Grid[I+1][J+1],Grid[I][J+1]};
     Mesh->CreateTriangle(Group,B);
    }
   }
  }
  if(Mesh->Triangles().Num()!=Count)return false;
  FStaticMeshOperations::ComputeTriangleTangentsAndNormals(*Mesh);
  const auto Normals=After.GetTriangleNormals();
  auto Hardness=After.GetEdgeHardnesses();
  for(const FEdgeID Edge:Mesh->Edges().GetElementIDs()){
   const auto Adjacent=Mesh->GetEdgeConnectedTriangles(Edge);
   if(Adjacent.Num()!=2)return false;
   Hardness[Edge]=FVector3f::DotProduct(Normals[Adjacent[0]],Normals[Adjacent[1]])<.84f;
  }
  FStaticMeshOperations::ComputeTangentsAndNormals(*Mesh,EComputeNTBsFlags::Normals|EComputeNTBsFlags::Tangents|
    EComputeNTBsFlags::UseMikkTSpace);
  Copy->CommitMeshDescription(0);
  TArray<FText> Errors;
  Copy->Build(true,&Errors);
  if(!Errors.IsEmpty())return false;
  Copy->SetNegativeBoundsExtension(FVector::ZeroVector);
  Copy->SetPositiveBoundsExtension(FVector::ZeroVector);
  Copy->CalculateExtendedBounds();
  const FBox New=Copy->GetBoundingBox();
  const FVector Neg=New.Min-Original.Min,Pos=Original.Max-New.Max;
  if(FMath::Min(Neg.GetMin(),Pos.GetMin())<-.01||FMath::Max(Neg.GetMax(),Pos.GetMax())>2.)return false;
  Copy->SetNegativeBoundsExtension(Neg.ComponentMax(FVector::ZeroVector));
  Copy->SetPositiveBoundsExtension(Pos.ComponentMax(FVector::ZeroVector));
  Copy->CalculateExtendedBounds();
 }
 const FBox Current=Copy->GetBoundingBox();
 Other=Copy->GetBodySetup();
 return Other&&Other!=Body&&Other->GetCollisionTraceFlag()==Body->GetCollisionTraceFlag()&&
        Other->AggGeom.MakeDDCKey()==Hull&&Copy->GetNumTriangles(0)==Count&&
        Current.Min.Equals(Original.Min,.01)&&Current.Max.Equals(Original.Max,.01);
}

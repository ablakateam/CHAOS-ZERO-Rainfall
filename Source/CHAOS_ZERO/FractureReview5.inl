// Development only. Include inside Review42.inl after N=Frame++ (Count=1200).
// Proof.cpp needs GeometryCollection/GeometryCollection{Component,Object}.h
// and Components/SplineMeshComponent.h.
// These are reproducible contact sweeps, not a player input or district benchmark.
const int32 WindowF5=N/60,TickF5=N%60,FamilyF5=WindowF5/4,ToolF5=WindowF5%4;
const TCHAR* const NamesF5[]={TEXT("Concrete"),TEXT("Glass"),TEXT("Metal"),TEXT("Wood"),TEXT("Panel")};
const TCHAR* const FinishF5[]={TEXT("Concrete45"),TEXT("Glass45"),TEXT("Steel45"),TEXT("Grain45"),TEXT("Panel5")};
constexpr int32 SurfaceF5[]={0,2,1,4,7};
constexpr double DepthF5[]={32.,2.5,18.,22.,18.};
constexpr double SpeedF5[]={1400.,2500.,1950.,1650.};
auto WriteF5=[&](const TCHAR* LeafF5,const FString& DataF5){
 if(DataF5.IsEmpty())return;
 if(!FFileHelper::SaveStringToFile(DataF5,*(Folder/LeafF5),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
       &IFileManager::Get(),N==0?0u:uint32(FILEWRITE_Append)))
  Check(false,FString(TEXT("Fracture5 write "))+LeafF5);
};
const auto VecF5=[](const FVector& V5){
 return FString::Printf(TEXT(",%.8f,%.8f,%.8f"),V5.X,V5.Y,V5.Z);
};
FString TicksF5,StrikesF5,PartsF5,MotionF5,BindingsF5,EffectsF5,BarsF5,TexelsF5;
if(N==0){
 Free=true;Start(2099);Follow=false;
 Report+=TEXT("Fracture5 controlled scene sweeps. 20 independent specimens at 30 Hz. No replacement before repeat.\n");
 TicksF5=TEXT("frame,engine,window,groups,serial,uid,valid,root,broken,dynamic,transforms,hits,released,events1,unknown1,pieces1,events2,unknown2,pieces2\n");
 StrikesF5=TEXT("frame,engine,window,hit,family,tool,speed_cm_s,aim_index,sweep_item,source_uid,accepted,queued,strike_ms,aim_x,aim_y,aim_z,x,y,z,serial,dispatch_frame,slot,surface,variant,item,strain,radius,px,py,pz,uid,asset,sx,sy,sz\n");
 PartsF5=TEXT("window,hit,serial,event_frame,index,parent,leaf,volume_cm3,mass_kg,distance_cm,x,y,z,event_x,event_y,event_z\n");
 MotionF5=TEXT("frame,window,serial,index,x,y,z\n");
 TexelsF5=TEXT("frame,window,serial,uid,index,slot,face,qx,qy,qz,qw,ia,ax,ay,az,au,av,ib,bx,by,bz,bu,bv,ic,cx,cy,cz,cu,cv\n");
 BindingsF5=TEXT("frame,window,serial,exterior,interior,bound\n");
 EffectsF5=TEXT("window,hit,serial,dispatch_frame,rods,spark_frame,system\n");
 BarsF5=TEXT("frame,window,serial,dispatch_frame,index,uid,visible,model,finish,alpha,width,height,end_width,end_height,sx,sy,sz,ax,ay,az,bx,by,bz,x,y,z,ex,ey,ez,tx,ty,tz,ux,uy,uz\n");
}
if(TickF5==0){
 if(N)ClearRound();
 const double DepthNowF5=DepthF5[FamilyF5];
 const FString Intact5=FamilyF5==3?FString::Printf(TEXT("Grain45_%d"),ToolF5%3):FString("Cube");
 Debris(Intact5,FinishF5[FamilyF5],FVector(0.,0.,DepthNowF5*.5+.5),FVector(240.,132.,DepthNowF5),
        FRotator::ZeroRotator,FVector::ZeroVector,true);
 auto* SpecF5=Masonry.Num()==1&&Masonry[0].Model.IsValid()?
   Cast<UStaticMeshComponent>(Masonry[0].Model->GetRootComponent()):nullptr;
 Check(SpecF5&&SpecF5->IsSimulatingPhysics()&&GC5.IsEmpty()&&GC5Hits.IsEmpty()&&
       FVector::Dist2D(GetActorLocation(),FVector::ZeroVector)>1600.,
       FString::Printf(TEXT("Fracture5 specimen %d isolated"),WindowF5));
 if(SpecF5){
  SpecF5->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
  const auto Expected5=FName(*FString::Printf(TEXT("M_GC5_%s_Surface"),NamesF5[FamilyF5]));
  Check(SpecF5->GetMaterial(0)&&SpecF5->GetMaterial(0)->GetFName()==Expected5,
        FString::Printf(TEXT("Fracture5 specimen %d exterior matches its collection"),WindowF5));
  if(FamilyF5==2)SpecF5->ComponentTags.AddUnique(TEXT("Girder33"));
  if(FamilyF5==3)SpecF5->ComponentTags.AddUnique(TEXT("Wood33"));
  if(FamilyF5==4)SpecF5->ComponentTags.AddUnique(TEXT("ElectricalPanel5"));
 }
 ReviewImpact=true;ReviewFocus=FVector(0.,0.,15.);ReviewEye=FVector(44.,-238.,291.);
}

// Never infer a split from Strike's return value. Wait for the callback list
// to settle before locating a live child cluster on the same component.
const bool RepeatF5=TickF5>=31&&TickF5<=42&&GC5Hits.Num()==1&&GC5.Num()==1;
if(TickF5==10||RepeatF5){
 UPrimitiveComponent* ExpectedF5=nullptr;
 FVector AimF5=FVector::ZeroVector;
 int32 WantedF5=INDEX_NONE;
 if(!RepeatF5){
  if(Masonry.Num()==1&&Masonry[0].Model.IsValid()){
   ExpectedF5=Cast<UStaticMeshComponent>(Masonry[0].Model->GetRootComponent());
   if(ExpectedF5){
    const FVector OffsetF5(-.25,.12,.95);
    AimF5=ExpectedF5->Bounds.Origin+ExpectedF5->Bounds.BoxExtent*OffsetF5;
   }
  }
 }else{
  const auto& FirstF5=GC5Hits[0];
  auto* GCNowF5=GC5[0].Component.Get();
  bool ReadyF5=GCNowF5&&GCNowF5->IsRootBroken()&&FirstF5.Unmapped==0&&
      FirstF5.Pieces.Num()>=2&&FirstF5.Serial==GC5[0].Serial;
  for(const auto& ShardF5:FirstF5.Pieces)ReadyF5&=(Frame-ShardF5.EventFrame>=3);
  if(ReadyF5&&GC5RepeatTarget(FirstF5.Serial,AimF5,&WantedF5)&&WantedF5>=0&&
     GC5[0].Released.Contains(WantedF5)&&FirstF5.Pieces.ContainsByPredicate([&](const auto& PieceF5){
      return PieceF5.Index==WantedF5&&!PieceF5.bLeaf;
     }))ExpectedF5=GCNowF5;
 }
 const auto RailF5=(ReviewFocus-ReviewEye).Rotation();
 FHitResult ContactF5;
 bool FoundF5=false;
 if(ExpectedF5){
  for(const FVector OffsetF5:{FVector::ZeroVector,FVector(0.,7.,0.),FVector(0.,-7.,0.),
      FVector(0.,0.,7.),FVector(0.,0.,-7.),FVector(0.,14.,0.),FVector(0.,-14.,0.)}){
   const FVector AtF5=AimF5+RailF5.RotateVector(OffsetF5);
   const FVector ViewF5=RailF5.UnrotateVector(AtF5-ReviewEye);
   if(ViewF5.X<=0.||FMath::Abs(ViewF5.Y)>.53*ViewF5.X||FMath::Abs(ViewF5.Z)>.30*ViewF5.X)continue;
   FHitResult CandidateF5;
   if(!GetWorld()->SweepSingleByChannel(CandidateF5,ReviewEye,AtF5+(AtF5-ReviewEye).GetSafeNormal()*32.,
       FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(2.f),FCollisionQueryParams(NAME_None,false,this)))continue;
   if(CandidateF5.bStartPenetrating||CandidateF5.GetComponent()!=ExpectedF5||
      (RepeatF5&&CandidateF5.Item==INDEX_NONE))continue;
   if(!FoundF5){ContactF5=CandidateF5;FoundF5=true;}
   if(!RepeatF5||CandidateF5.Item==WantedF5){ContactF5=CandidateF5;break;}
  }
 }
 if(FoundF5){
  const int32 PrevF5=GC5Hits.Num();
  const uint32 UIDBeforeF5=ExpectedF5->GetUniqueID();
  const FVector PushF5=(ContactF5.ImpactPoint-ReviewEye).GetSafeNormal()*SpeedF5[ToolF5];
  const double BeginF5=FPlatformTime::Seconds();
  const bool AcceptedF5=Strike(ContactF5,PushF5,ToolF5);
  const double ElapsedF5=(FPlatformTime::Seconds()-BeginF5)*1000.;
  auto* ActiveF5=GC5.Num()==1?GC5[0].Component.Get():nullptr;
  const bool QueuedF5=GC5Hits.Num()==PrevF5+1;
  const bool BoundF5=QueuedF5&&ActiveF5&&ActiveF5->GetRestCollection()&&
       GC5Hits[PrevF5].Serial==GC5[0].Serial&&GC5Hits[PrevF5].Frame==Frame&&
       GC5Hits[PrevF5].Surface==SurfaceF5[FamilyF5]&&GC5Hits[PrevF5].Tool==ToolF5&&
       (!RepeatF5||ActiveF5==ExpectedF5);
  Check(AcceptedF5&&BoundF5,FString::Printf(TEXT("Fracture5 window %d hit %d dispatched"),WindowF5,PrevF5+1));
  StrikesF5+=FString::Printf(TEXT("%d,%llu,%d,%d,%s,%d,%.4f,%d,%d,%u,%d,%d,%.7f"),
    N,(unsigned long long)GFrameCounter,WindowF5,PrevF5+1,NamesF5[FamilyF5],ToolF5,SpeedF5[ToolF5],
    WantedF5,int32(ContactF5.Item),UIDBeforeF5,int(AcceptedF5),int(QueuedF5),ElapsedF5);
  StrikesF5+=VecF5(AimF5)+VecF5(ContactF5.ImpactPoint);
  if(QueuedF5&&ActiveF5){
   const auto& StrikeF5=GC5Hits[PrevF5];
   StrikesF5+=FString::Printf(TEXT(",%d,%d,%d,%d,%d,%d,%.8f,%.8f"),
    StrikeF5.Serial,StrikeF5.Frame,StrikeF5.Tool,StrikeF5.Surface,StrikeF5.Variant,StrikeF5.Item,
    double(StrikeF5.Strain),double(StrikeF5.Radius));
   StrikesF5+=VecF5(FVector(StrikeF5.Point));
   StrikesF5+=FString::Printf(TEXT(",%u,%s"),ActiveF5->GetUniqueID(),*GetPathNameSafe(ActiveF5->GetRestCollection()));
   StrikesF5+=VecF5(ActiveF5->GetComponentScale());
  }else StrikesF5+=TEXT(",-1,-1,-1,-1,-1,-1,0,0,0,0,0,0,none,0,0,0");
  StrikesF5+=TEXT("\n");
 }
}

auto* LiveF5=GC5.Num()==1?GC5[0].Component.Get():nullptr;
const bool ValidF5=LiveF5&&LiveF5->HasValidPhysicsState()&&LiveF5->IsVisible()&&LiveF5->GetRestCollection();
const int32 SerialF5=LiveF5?GC5[0].Serial:INDEX_NONE;
int32 SamplesF5=0;
if(ValidF5){
 const auto& GroupF5=GC5[0];
 const auto& PoseF5=LiveF5->GetComponentSpaceTransforms3f();
 SamplesF5=PoseF5.Num()==GroupF5.LocalCentres.Num()?PoseF5.Num():0;
 auto* OuterMatF5=LiveF5->GetMaterial(0);
 auto* InnerMatF5=LiveF5->GetMaterial(1);
 const auto& SlotsF5=LiveF5->GetRestCollection()->Materials;
 const bool MatOkF5=OuterMatF5&&InnerMatF5&&OuterMatF5!=InnerMatF5&&SlotsF5.Num()==2&&
      SlotsF5[0]==OuterMatF5&&SlotsF5[1]==InnerMatF5&&
      GroupF5.Exterior==OuterMatF5->GetFName()&&GroupF5.Interior==InnerMatF5->GetFName();
 BindingsF5+=FString::Printf(TEXT("%d,%d,%d,%s,%s,%d\n"),N,WindowF5,SerialF5,
   *GetPathNameSafe(OuterMatF5),*GetPathNameSafe(InnerMatF5),int(MatOkF5));
 const FTransform WorldF5=LiveF5->GetComponentTransform();
 // Rigid GC rendering uses baked UV0 and one transform per vertex (BoneMap).
 // Re-read the largest non-degenerate mapped triangle per leaf and material
 // on every frame. Store actual world vertices, not a precomputed drift.
 // A separate COM-space rotation and fracture5-motion.csv provide the body
 // reference. The controlled specimens have unit component scale.
 const auto MeshF5=LiveF5->GetRestCollection()->GetGeometryCollection();
 const auto* UVF5=MeshF5?MeshF5->FindUVLayer(0):nullptr;
 const auto BodiesF5=LiveF5->GetCurrentTransforms();
 if(MeshF5&&UVF5&&UVF5->Num()==MeshF5->Vertex.Num()&&
    MeshF5->BoneMap.Num()==MeshF5->Vertex.Num()&&BodiesF5.Num()==SamplesF5&&
    MeshF5->MaterialID.Num()==MeshF5->Indices.Num()){
  TArray<int32> FacesF5;
  TArray<double> AreasF5;
  FacesF5.Init(INDEX_NONE,2*SamplesF5);
  AreasF5.Init(0.,2*SamplesF5);
  const auto& VertsF5=MeshF5->Vertex;
  const auto& BonesF5=MeshF5->BoneMap;
  for(int32 IF5=0;IF5<MeshF5->Indices.Num();++IF5){
   const auto TF5=MeshF5->Indices[IF5];
   const int32 SlotF5=MeshF5->MaterialID[IF5];
   if(SlotF5<0||SlotF5>1||!VertsF5.IsValidIndex(TF5.X)||
      !VertsF5.IsValidIndex(TF5.Y)||!VertsF5.IsValidIndex(TF5.Z))continue;
   const int32 BoneF5=BonesF5[TF5.X];
   if(BoneF5<0||BoneF5>=SamplesF5||BonesF5[TF5.Y]!=BoneF5||BonesF5[TF5.Z]!=BoneF5)continue;
   const auto UF5=(*UVF5)[TF5.Y]-(*UVF5)[TF5.X],VF5=(*UVF5)[TF5.Z]-(*UVF5)[TF5.X];
   if(FMath::Abs(double(UF5.X)*VF5.Y-double(UF5.Y)*VF5.X)<=1.e-12)continue;
   const double AreaF5=FVector3f::CrossProduct(VertsF5[TF5.Y]-VertsF5[TF5.X],
                                              VertsF5[TF5.Z]-VertsF5[TF5.X]).SizeSquared();
   const int32 KeyF5=2*BoneF5+SlotF5;
   if(AreaF5>AreasF5[KeyF5]){AreasF5[KeyF5]=AreaF5;FacesF5[KeyF5]=IF5;}
  }
  for(int32 KeyF5=0;KeyF5<FacesF5.Num();++KeyF5){
   const int32 IF5=FacesF5[KeyF5],BoneF5=KeyF5/2;
   if(IF5==INDEX_NONE)continue;
   const auto TF5=MeshF5->Indices[IF5];
   const FQuat QF5=WorldF5.GetRotation()*BodiesF5[BoneF5].GetRotation();
   TexelsF5+=FString::Printf(TEXT("%d,%d,%d,%u,%d,%d,%d,%.12f,%.12f,%.12f,%.12f"),
    N,WindowF5,SerialF5,LiveF5->GetUniqueID(),BoneF5,KeyF5%2,IF5,QF5.X,QF5.Y,QF5.Z,QF5.W);
   for(const int32 IdF5:{TF5.X,TF5.Y,TF5.Z}){
    const FVector PositionF5=WorldF5.TransformPosition(
      FTransform(PoseF5[BonesF5[IdF5]]).TransformPosition(FVector(VertsF5[IdF5])));
    const auto CoordF5=(*UVF5)[IdF5];
    TexelsF5+=FString::Printf(TEXT(",%d,%.9f,%.9f,%.9f,%.12g,%.12g"),
      IdF5,PositionF5.X,PositionF5.Y,PositionF5.Z,double(CoordF5.X),double(CoordF5.Y));
   }
   TexelsF5+=TEXT("\n");
  }
 }
 for(int32 JF5=0;JF5<SamplesF5;++JF5){
  const FVector CentreF5=WorldF5.TransformPosition(
      FTransform(PoseF5[JF5]).TransformPosition(GroupF5.LocalCentres[JF5]));
  MotionF5+=FString::Printf(TEXT("%d,%d,%d,%d"),N,WindowF5,SerialF5,JF5)+VecF5(CentreF5)+TEXT("\n");
 }
 for(const auto& RodF5:GroupF5.Rods){
  auto* BarF5=RodF5.Model.Get();
  if(!BarF5||!PoseF5.IsValidIndex(RodF5.Index))continue;
  const FTransform LeafF5(PoseF5[RodF5.Index]);
  const FTransform TubeF5=BarF5->GetComponentTransform();
  const bool VisibleF5=BarF5->IsRegistered()&&BarF5->IsVisible()&&BarF5->GetAttachParent()==LiveF5;
  BarsF5+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%u,%d,%s,%s,%.8f"),N,WindowF5,SerialF5,
      RodF5.StrikeFrame,RodF5.Index,BarF5->GetUniqueID(),int(VisibleF5),*GetPathNameSafe(BarF5->GetStaticMesh()),
      *GetPathNameSafe(BarF5->GetMaterial(0)),double(RodF5.Alpha));
  const auto StartScaleF5=BarF5->GetStartScale(),EndScaleF5=BarF5->GetEndScale();
  BarsF5+=FString::Printf(TEXT(",%.8f,%.8f,%.8f,%.8f"),
    StartScaleF5.X,StartScaleF5.Y,EndScaleF5.X,EndScaleF5.Y);
  // Independent expected leaf attachment and straight length. Measure the
  // deformed spline from the live component, including nonuniform world scale.
  BarsF5+=VecF5(TubeF5.GetScale3D())+VecF5(WorldF5.TransformPosition(LeafF5.TransformPosition(RodF5.Start)))+
      VecF5(WorldF5.TransformPosition(LeafF5.TransformPosition(RodF5.End)))+
      VecF5(TubeF5.TransformPosition(BarF5->GetStartPosition()))+
      VecF5(TubeF5.TransformPosition(BarF5->GetEndPosition()))+
      VecF5(TubeF5.TransformVector(BarF5->GetStartTangent()))+
      VecF5(TubeF5.TransformVector(BarF5->GetEndTangent()))+TEXT("\n");
 }
}
TicksF5+=FString::Printf(TEXT("%d,%llu,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d"),N,
 (unsigned long long)GFrameCounter,WindowF5,GC5.Num(),SerialF5,LiveF5?LiveF5->GetUniqueID():0u,
 int(ValidF5),LiveF5?LiveF5->GetRootIndex():INDEX_NONE,int(LiveF5&&LiveF5->IsRootBroken()),
 int(LiveF5&&LiveF5->GetIsObjectDynamic()),SamplesF5,GC5Hits.Num(),LiveF5?GC5[0].Released.Num():0);
for(int32 KF5=0;KF5<2;++KF5){
 if(!GC5Hits.IsValidIndex(KF5)){TicksF5+=TEXT(",0,0,0");continue;}
 const auto& EventF5=GC5Hits[KF5];
 TicksF5+=FString::Printf(TEXT(",%d,%d,%d"),EventF5.Events,EventF5.Unmapped,EventF5.Pieces.Num());
 if(TickF5==59){
  EffectsF5+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%s\n"),WindowF5,KF5+1,EventF5.Serial,EventF5.Frame,
      EventF5.Rods,EventF5.SparkFrame,Systems.IsValidIndex(3)?*GetPathNameSafe(Systems[3].Get()):TEXT("none"));
  for(const auto& PieceF5:EventF5.Pieces){
   PartsF5+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%.10f,%.10f,%.8f"),
    WindowF5,KF5+1,EventF5.Serial,PieceF5.EventFrame,PieceF5.Index,PieceF5.Parent,int(PieceF5.bLeaf),
    double(PieceF5.Volume),double(PieceF5.Mass),double(PieceF5.Distance));
   PartsF5+=VecF5(FVector(PieceF5.Location))+VecF5(FVector(PieceF5.EventLocation))+TEXT("\n");
  }
 }
}
TicksF5+=TEXT("\n");
if(TickF5==59){
 bool CompleteF5=GC5Hits.Num()==2&&ValidF5&&LiveF5->IsRootBroken()&&!Crushed&&Screen==EScreen::Run;
 for(const auto& EventF5:GC5Hits){
  CompleteF5&=EventF5.Serial==SerialF5&&EventF5.Unmapped==0&&EventF5.Events>0&&EventF5.Pieces.Num()>=2;
  for(const auto& PieceF5:EventF5.Pieces)CompleteF5&=Frame-PieceF5.EventFrame>=3;
 }
 Check(CompleteF5,FString::Printf(TEXT("Fracture5 window %d two physical responses"),WindowF5));
}
WriteF5(TEXT("fracture5-ticks.csv"),TicksF5);
WriteF5(TEXT("fracture5-strikes.csv"),StrikesF5);
WriteF5(TEXT("fracture5-pieces.csv"),PartsF5);
WriteF5(TEXT("fracture5-motion.csv"),MotionF5);
WriteF5(TEXT("fracture5-texels.csv"),TexelsF5);
WriteF5(TEXT("fracture5-bindings.csv"),BindingsF5);
WriteF5(TEXT("fracture5-effects.csv"),EffectsF5);
WriteF5(TEXT("fracture5-bars.csv"),BarsF5);

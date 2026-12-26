// Development-only, included by Review42.inl after N=Frame++. Four materials
// × four game slots × 60 ticks. The camera sweeps measure the response to
// controlled contacts. The player's throwing animation is tested separately.
const int Window45=N/60,Local45=N%60,Group45=Window45/4,Slot45=Window45%4;
const TCHAR* const Material45[]={TEXT("concrete"),TEXT("glass"),TEXT("metal"),TEXT("wood")};
const TCHAR* const Finish45[]={TEXT("Concrete45"),TEXT("Glass45"),TEXT("Steel45"),TEXT("Grain45")};
constexpr int Surface45[]={0,2,1,4};
constexpr double Depth45[]={32.,12.,18.,22.};
constexpr double Speed45[]={1400.,2500.,1950.,1650.};
if(!Local45){
 if(!N){
  Free=true;Start(2099);Follow=false;
  Report+=TEXT("Fracture45 controlled visibility sweeps on the open lane, two contacts per specimen. Materials concrete, glass, metal, wood. Slots 0..3 in each.\n");
 }else{
  // Cut between independent specimens only. The second contact in each
  // shot can only hit a residual of the first, including a settled ISM.
  ClearRound();
 }
 const double Thickness45=Depth45[Group45];
 Debris("Cube",Finish45[Group45],FVector(0.,0.,Thickness45*.5+.5),
        FVector(240.,132.,Thickness45),FRotator::ZeroRotator,FVector::ZeroVector,true);
 auto* Plate45=Masonry.Num()==1&&Masonry[0].Model.IsValid()?
    Cast<UStaticMeshComponent>(Masonry[0].Model->GetRootComponent()):nullptr;
 Check(Plate45&&Plate45->IsSimulatingPhysics()&&FVector::Dist2D(GetActorLocation(),FVector::ZeroVector)>1600.,
       FString::Printf(TEXT("Fracture45 specimen %d live in isolated lane"),Window45));
 if(Plate45){
  // Debris normally starts tumbling. Lay the unbroken specimen at rest.
  Plate45->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
  if(Group45==2)Plate45->ComponentTags.AddUnique(TEXT("Girder33"));
  if(Group45==3)Plate45->ComponentTags.AddUnique(TEXT("Wood33"));
 }
 ReviewImpact=true;
 ReviewFocus=FVector(0.,0.,15.);
 ReviewEye=FVector(44.,-238.,291.);
}

if(Local45==10||Local45==31){
 const bool Repeat45=Local45==31;
 const FRotator Lens45=(ReviewFocus-ReviewEye).Rotation();
 double Best45=0.;
 FHitResult Contact45;
 const TCHAR* State45=TEXT("miss");
 auto Consider45=[&](UStaticMeshComponent* C45,const FTransform& Tx45,int Item45,const TCHAR* Kind45){
  if(!C45->GetStaticMesh()||C45->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)return;
  const auto Bounds45=C45->GetStaticMesh()->GetBounds();
  const FVector Ext45=Bounds45.BoxExtent*Tx45.GetScale3D().GetAbs();
  const FVector Centre45=Tx45.TransformPosition(Bounds45.Origin);
  // Prefer the largest remaining panel near the middle of this shot.
  const double Rank45=Ext45.X*Ext45.Y*Ext45.Z/(1.+FVector::DistSquared(Centre45,ReviewFocus)/22500.);
  if(Rank45<=Best45)return;
  for(const FVector Offset45:{FVector(-.25,.12,.95),FVector::ZeroVector,FVector(.42,0,0),
                              FVector(-.42,0,0),FVector(0,.42,0),FVector(0,-.42,0)}){
   const FVector At45=Tx45.TransformPosition(Bounds45.Origin+Bounds45.BoxExtent*Offset45);
   const FVector View45=Lens45.UnrotateVector(At45-ReviewEye);
   if(View45.X<=0.||FMath::Abs(View45.Y)>.51*View45.X||FMath::Abs(View45.Z)>.285*View45.X)continue;
   FHitResult Hit45;
   const FVector End45=At45+(At45-ReviewEye).GetSafeNormal()*32.;
   if(!GetWorld()->SweepSingleByChannel(Hit45,ReviewEye,End45,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(2.f),FCollisionQueryParams(NAME_None,false,this)))continue;
   if(Hit45.bStartPenetrating||Hit45.GetComponent()!=C45||(Item45!=INDEX_NONE&&Hit45.Item!=Item45))continue;
   if(SurfaceOf(Hit45)!=Surface45[Group45])continue;
   Contact45=Hit45;Best45=Rank45;State45=Kind45;
   return;
  }
 };
 auto Moving45=[&](const auto& Pieces45,const TCHAR* Kind45){
  for(const auto& F45:Pieces45)if(F45.Large&&F45.Model.IsValid()){
   auto* C45=Cast<UStaticMeshComponent>(F45.Model->GetRootComponent());
   if(C45)Consider45(C45,C45->GetComponentTransform(),INDEX_NONE,Kind45);
  }
 };
 Moving45(Masonry,TEXT("solver"));
 Moving45(Runout,TEXT("runout"));
 for(const auto& Owner45:Ruins)if(Owner45.IsValid()){
  auto* Batch45=Cast<UInstancedStaticMeshComponent>(Owner45->GetRootComponent());
  if(!Batch45||!Batch45->ComponentHasTag(TEXT("Rubble")))continue;
  for(int I45=0;I45<Batch45->GetInstanceCount();++I45){
   FTransform Tx45;
   if(Batch45->GetInstanceTransform(I45,Tx45,true))Consider45(Batch45,Tx45,I45,TEXT("settled"));
  }
 }

 const int Before45=Masonry.Num(),Children45=SplitChildren;
 const auto* Body45=Cast<UStaticMeshComponent>(Contact45.GetComponent());
 const FString Shape45=Body45?GetNameSafe(Body45->GetStaticMesh()):TEXT("none");
 const FVector Point45=Contact45.ImpactPoint;
 const FVector Incoming45=(Point45-ReviewEye).GetSafeNormal()*Speed45[Slot45];
 const double Begin45=FPlatformTime::Seconds();
 const bool Accepted45=Best45>0.&&Rebreaks==int(Repeat45)&&Strike(Contact45,Incoming45,Slot45);
 const double Cost45=(FPlatformTime::Seconds()-Begin45)*1000.;
 const bool Ok45=Accepted45&&Rebreaks==int(Repeat45)+1&&!Crushed&&PeakFalls<=Rigid13::Falls(*this);
 Check(Ok45,FString::Printf(TEXT("Fracture45 frame %d %s slot %d hit %d on %s %s"),N,
       Material45[Group45],Slot45,1+int(Repeat45),State45,*Shape45));
 FString Line45;
 if(N==10)Line45=TEXT("frame,frame_s,window,material,slot,hit,source,mesh,x_cm,y_cm,z_cm,input_cm_s,accepted,children,solver_before,solver_after,peak_solver,runout,settled_blocks,strike_ms\n");
 Line45+=FString::Printf(TEXT("%d,%.6f,%d,%s,%d,%d,%s,%s,%.3f,%.3f,%.3f,%.2f,%d,%d,%d,%d,%d,%d,%d,%.6f\n"),
  N,N/30.,Window45,Material45[Group45],Slot45,1+int(Repeat45),State45,*Shape45,
  Point45.X,Point45.Y,Point45.Z,Speed45[Slot45],int(Ok45),SplitChildren-Children45,
  Before45,Masonry.Num(),PeakFalls,Runout.Num(),SettledBlocks,Cost45);
 if(!FFileHelper::SaveStringToFile(Line45,*(Folder/TEXT("fracture-review45.csv")),
     FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append))
  Check(false,TEXT("Write fracture-review45.csv"));
}
if(Local45==59)Check(!Crushed&&Screen==EScreen::Run&&Rebreaks==2&&PeakFalls<=Rigid13::Falls(*this),
  FString::Printf(TEXT("Fracture45 window %d completed both hits within budget"),Window45));

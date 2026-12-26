// R13, inside Reels13.cpp. Development only. A collapse seen quietly, to judge smoke, debris and ways of falling.
//  -ZeroTake10=0  A lens that walks round one house at the height of the first floor.
//  -ZeroTake10=1  From the air: five houses of the avenue go one after the other.
//  -ZeroTake10=2  Straight down on the same.
//  -ZeroTake10=3  One whole house from roof to street, seen from above the avenue.
//  -ZeroManner13=0..5 forces one way of falling.
//  Toll13: twenty people nobody sees stand before each house, still, and the rule of a duel decides about each of them.
{
 int32 Kind13=0;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Kind13);
 static TArray<int32> Row13;
 if(!N){
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  BeginMatch8(Seed);Follow=false;Row13.Reset();
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FMath::Abs(City[I].P.Y)<1100.&&FMath::Abs(City[I].P.X)<4200.)Row13.Add(I);
  Row13.Sort([this](int32 A,int32 B){return FMath::Abs(City[A].P.X+1340.)<FMath::Abs(City[B].P.X+1340.);});
  Check(Row13.Num()>4&&Rival8&&Duel8,"The avenue has its houses");
 }
 if(Row13.Num()&&Rival8&&Duel8){
  Clean=true;SafetyProbe=true;Rival8->Puppet8=true;
  Duel8->Stage=EStage8::Fight;Duel8->Clock=FMath::Min(Duel8->Clock,5.f);Duel8->Quiet=0.f;
  if(!N){
   SetActorLocation(FVector(-3900.,60.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();Look=FRotator::ZeroRotator;
   Rival8->Place(FVector(3900.,-100.,0.),180.,7);
  }
  const auto Hit=[&](int32 I){
   const auto& B=City[Row13[I]];
   QueueSection(Row13[I],2.f);
   const FVector P=B.P+B.R.RotateVector(FVector(-120.+90.*I,-6.,Kind13?700.+260.*(I%3):900.));
   Topples10->Strike(*this,Row13[I],P,B.R.RotateVector(FVector(0.,-1.,0.)),I%4);
  };
  if(Kind13==0||Kind13==3){if(N==20)Hit(0);}
  else for(int32 I=0;I<5;++I)if(N==20+46*I)Hit(I);
  struct FStand13{FVector P;int32 House=0;bool Dead=false;TSet<const UPrimitiveComponent*> Met;int32 Grazed=0,Late=0;bool Under=false;};
  static TArray<FStand13> Crowd13;
  static TMap<const UPrimitiveComponent*,FTransform> Last13;
  const int32 Hit13=Kind13==0||Kind13==3?1:5;
  if(!N){
   Crowd13.Reset();Last13.Reset();
   for(int32 I=0;I<Hit13;++I)for(double X:{-400.,-200.,0.,200.,400.})for(double Y:{-120.,-260.,-420.,-600.}){
    const auto& H=City[Row13[I]];
    auto& M=Crowd13.AddDefaulted_GetRef();M.P=H.P+H.R.RotateVector(FVector(X,Y,0.));M.P.Z=97.;M.House=I;
   }
  }
  const auto Judge13=[&](AActor* A){
   auto* C=A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
   if(!C||!C->ComponentHasTag(Weight8::Tag))return;
   const FTransform Now13=C->GetComponentTransform(),Was13=Last13.FindRef(C);
   const bool Known13=Last13.Contains(C);
   Last13.Add(C,Now13);
   if(!Known13)return;
   const FVector V13=(Now13.GetLocation()-Was13.GetLocation())*30.;
   const double Spin13=Was13.GetRotation().AngularDistance(Now13.GetRotation())*30.*C->Bounds.SphereRadius;
   if(-V13.Z<110.&&V13.Size()+Spin13<235.)return;
   for(auto& M:Crowd13)if(!M.Dead&&FVector::DistSquared(M.P,C->Bounds.Origin)<FMath::Square(C->Bounds.SphereRadius+110.)&&
     C->OverlapComponent(M.P,FQuat::Identity,FCollisionShape::MakeCapsule(34.f,88.f))){
    FVector Near13=C->Bounds.Origin;
    C->GetClosestPointOnCollision(M.P+FVector(0.,0.,88.),Near13);
    if(Weight8::Lethal(*C,V13,Near13.Z-M.P.Z)){if(!M.Met.Contains(C))M.Dead=true;else{++M.Late;if(!Rigid13::Old())M.Dead=true;}}
    else if(!M.Met.Contains(C)){M.Met.Add(C);++M.Grazed;}
   }
  };
  for(const auto& F:Masonry)if(F.Large)Judge13(F.Model.Get());
  for(const auto& F:Runout)if(F.Large)Judge13(F.Model.Get());
  if(Topples10&&!Rigid13::Old())for(const auto& T:Topples10->Live)for(auto& M:Crowd13){
   FVector V13;
   if(!M.Dead&&T->Over13(*this,M.P+FVector(0.,0.,55.),V13))M.Dead=M.Under=true;
  }
  if(N==Count-1)for(int32 I=0;I<Hit13;++I){
   int32 Dead=0,Only=0,Late=0,Under=0;FString Map13;
   for(const auto& M:Crowd13)if(M.House==I){
    Dead+=M.Dead;Only+=!M.Dead&&M.Grazed>0;Late+=M.Late>0;Under+=M.Under;
    Map13+=M.Under?TEXT("H"):M.Late?TEXT("l"):M.Dead?TEXT("X"):M.Grazed?TEXT("g"):TEXT(".");
   }
   Report+=FString::Printf(TEXT("Toll13 house %d section %d dead %d of 20, only grazed %d, killed by a piece that had grazed them %d, by the house itself %d | %s\n"),I,Row13[I],Dead,Only,Late,Under,*Map13);
  }
  const auto& B=City[Row13[0]];
  const FVector Front=B.P+B.R.RotateVector(FVector(0.,-500.,0.));
  const double U=double(N)/FMath::Max(1,Count-1);
  ReviewImpact=true;
  if(Kind13==0){
   const double Az=FMath::Lerp(-58.,24.,FMath::SmoothStep(0.,1.,U));
   ReviewEye=B.P+B.R.RotateVector(FRotator(0.,Az,0.).RotateVector(FVector(0.,-2350.,0.)))+FVector(0.,0.,430.);
   ReviewEye.Y=FMath::Clamp(ReviewEye.Y,-560.,560.);
   ReviewFocus=Front+FVector(0.,0.,760.);
  }else if(Kind13==1){
   const double Az=FMath::Lerp(200.,290.,U);
   ReviewEye=FVector(-600.,0.,0.)+FRotator(0.,Az,0.).Vector()*FMath::Lerp(5200.,3300.,FMath::SmoothStep(0.,1.,U))+FVector(0.,0.,FMath::Lerp(6800.,5200.,U));
   ReviewFocus=FVector(-700.,0.,500.);
  }else if(Kind13==3){
   ReviewEye=Front*FVector(1.,1.,0.)+FVector(2750.,B.P.Y>0.?-640.:640.,2900.);
   ReviewFocus=Front*FVector(1.,1.,0.)+FVector(-120.,0.,880.);
  }else{ReviewEye=FVector(-700.,-40.,9000.);ReviewFocus=FVector(-690.,0.,0.);}
  if(N==Count-1)Check(City[Row13[0]].Down&&!Crushed,"The first house is down");
 }
}

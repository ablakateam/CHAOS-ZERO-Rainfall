// A real storefront surface, selected from the built district. Move the
// scripted camera carrier through the same clearance range on both passes.
if(Time36>=2250&&Time36<2370){
 const int K37=Time36-2250;
 if(K37==0){
  Next(3);Free=true;Start(2099);Follow=false;Inspect=false;
  FirstPerson=true;ReviewImpact=false;Clean=false;Equip(0);
 }
 FVector Probe37(-2300.,0.,168.);
 const FVector Side37(0.,-1.,0.);
 FHitResult Facade37;
 const FCollisionQueryParams Skip37(NAME_None,false,this);
 bool Found37=false;
 for(double X37:{-2300.,-2110.,-2430.,-1420.,-1780.,-4140.}){
  Probe37.X=X37;
  if(GetWorld()->LineTraceSingleByChannel(Facade37,Probe37,Probe37+Side37*1450.,ECC_Visibility,Skip37)&&
    Facade37.Distance>666.&&Facade37.Distance<910.&&Facade37.ImpactNormal.Y>.92){
   Found37=true;break;
  }
 }
 if(K37==0)Check(Found37,"Wall path hits a real district surface");
 const double Approach37=FMath::SmoothStep(0.,26.,double(K37))-
                         FMath::SmoothStep(56.,77.,double(K37))+
                         FMath::SmoothStep(81.,101.,double(K37));
 const double Range37=FMath::Lerp(181.,51.,Approach37);
 const FVector Stop37=Found37?Facade37.ImpactPoint:Probe37+Side37*735.;
 SetActorLocation(Stop37-Side37*Range37-FVector(0.,0.,70.),false,nullptr,ETeleportType::TeleportPhysics);
 Look=FRotator(0.,-90.,0.);
 if(K37==35)Equip(2);
 if(K37==80)ToggleView();
 if(K37==33||K37==54)Check(InFirst()&&Obstruction36>.42f,
  FString::Printf(TEXT("Wall sample %d engaged %.3f, surface distance %.2f cm"),K37,Obstruction36,Range37));
 if(K37==79)Check(Obstruction36<.19f,FString::Printf(TEXT("Wall recovery %.3f"),Obstruction36));
 if(K37==113)Check(!InFirst(),"Shoulder camera at matching wall approach");
}

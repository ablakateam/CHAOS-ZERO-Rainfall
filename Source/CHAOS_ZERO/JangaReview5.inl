// Diagnostic sequence at real clock rate. Calls the same runtime families
// as gameplay in a clear lane. District and knockout films cover collisions.
const bool Distant5=FParse::Param(FCommandLine::Get(),TEXT("ZeroJangaFar5"));
if(N==0){
 Free=true;Start(2099);Follow=false;
 Check(Layers5.Ready(),"Janga5 complete library in cooked game");
 Report+=TEXT("Controlled Niagara event sequence at two lens distances. Not a gameplay benchmark.\n");
}
const int32 Take5=N/90,Tick5=N%90;
FVector Ground5(400.,32.,PavingZ(FVector(400.,32.,0.)));
// The first run struck sheltered or draining asphalt. For water evidence,
// move the contact AND both lenses together to the nearest real depression.
// Keep take 12 on the original dry control. Never override the rain field.
if((Take5==11||Take5==13)&&Life37){
 for(int32 D5=0;D5<=1400;D5+=25){
  FVector Wet5(330.+D5,80.,0.);
  Wet5.Z=PavingZ(Wet5);
  if(Life37->Film38(*this,Wet5,Wet5.Z)>=2.6){Ground5=Wet5;break;}
 }
 if(!Tick5)Check(Life37->Film38(*this,Ground5,Ground5.Z)>=2.6,
  FString::Printf(TEXT("Janga5 wet approach %d, X %.0f cm"),Take5,Ground5.X));
}
const FVector Axis5=FVector(-1.,.039,0.).GetSafeNormal();
if(Tick5==0&&N!=0&&Take5<=22)ClearRound();
ReviewImpact=true;
ReviewEye=Ground5+Axis5*(Distant5?4260.:Take5<9?1535.:870.)+FVector(0.,0.,Distant5?404.:172.);
ReviewFocus=Ground5+FVector(0.,0.,Take5<9?222.:96.);
if(Gallery6&&Take5==18&&!Distant5){
 // Keep the camera exactly 20 m from the pane for this readability check.
 ReviewFocus=Ground5+FVector(0.,0.,94.);
 ReviewEye=ReviewFocus+Axis5*2000.;
}
if(Gallery6&&Take5>=19){
 ReviewEye=Ground5+Axis5*(Distant5?4260.:Take5>=22?2190.:1440.)+FVector(0.,0.,260.);
 ReviewFocus=Ground5+FVector(0.,0.,Take5>=22?420.:245.);
}
if(Tick5==12){
 static constexpr const TCHAR* Names5[]={
  TEXT("Blast_01_Breach"),TEXT("Blast_02_Vault"),TEXT("Blast_03_Double"),TEXT("Blast_04_Horizon"),
  TEXT("Blast_05_Grid"),TEXT("Blast_06_Bedrock"),TEXT("Blast_07_Cascade"),TEXT("Blast_08_Zero")};
 const FVector Air5=Ground5+FVector(0.,0.,205.);
 if(Take5<9){
  const FString Sound5=Names5[Take5%8];
  Cue42(Sound5,"vfx_spawn",Air5,.72f);
  Flash(Air5,true);
  Check(Layers5.Blast(*this,Sound5,Air5,.92f,Take5==8),FString::Printf(TEXT("Janga5 event %d"),Take5));
 }else if(Take5==9){
  Check(Layers5.Wave(*this,Ground5,1.f),"Janga5 ground wave");
 }else if(Take5==10){
  Cue42("Facade","secondary_break",Air5,.44f);
  Check(Layers5.Fracture(*this,Air5,1.f,"Facade"),"Janga5 facade");
 }else if(Take5==11||Take5==12){
  Cue42("Concrete_Hit","slab_contact",Ground5,.47f);
  Layers5.Landing(*this,Ground5,Take5==11?545.f:65.f,.87f,"Concrete_Hit");
 }else if(Take5==13){
  Cue42("Concrete_Hit","knockout",Ground5,.47f);
  Layers5.Knockout(*this,Ground5);
  Check(Layers5.BodyWater(*this,Ground5),"Janga5 wet body contact");
 }else if(Take5<=15){
  Burn(Ground5,Take5==14);
  Check(!Fires.IsEmpty()&&Fires.Last().Layered5,"Janga5 live fire site");
 }else if(Take5<=18){
  SurfaceContact(Take5-16,Ground5+FVector(0,0,94),Axis5,2480.f);
  if(Take5==17)FX(3,Ground5+FVector(0,0,94),.61f);
 }else if(Take5==19){
  HydrantJet(Ground5);
  Check(!Jets.IsEmpty(),"Gallery6 hydrant opened");
 }else if(Take5==20){
  Check(Layers5.Wave(*this,Ground5,1.52f),"Gallery6 wide wave in current wind");
 }else if(Take5==21){
  Debris("Cell379","Kit",Ground5+FVector(0,-95,733),FVector(148,145,184),
         FRotator(31,26,8),FVector(0,134,-140),true);
 }else if(Take5==22){
  // Leave the scene untouched for 11.6 seconds to show buoyant drift.
  Cue42("Blast_04_Horizon","vfx_spawn",Air5,.72f);
  Flash(Air5,true);
  Check(Layers5.Blast(*this,"Blast_04_Horizon",Air5,1.15f,true),"Gallery6 sustained smoke");
 }
}
if(Take5==2&&Tick5==24){
 const FVector Pulse5=Ground5+FVector(60.,-112.,191.);
 Flash(Pulse5,true);
 Layers5.Blast(*this,"Blast_03_Double",Pulse5,.56f);
}

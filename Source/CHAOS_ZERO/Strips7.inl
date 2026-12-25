// WO7-2. The film callback sees actual strip components, after attachments
// and camera updates. Buffer records in memory, then write once per film.
if(NovaBody6){
 FString& Lines7=*StripBuffer7;
 if(Frame==1){
  Lines7.Reserve(650000);
  Lines7=TEXT("frame,engine,item,side,visible,first,body_first,primary_first,secondary_first,mesh,edge_x,edge_y,edge_z,join_x,join_y,join_z,radius_x,radius_y,clock_s,screen_s,held_screen_s,matched_bound\n");
 }
 const auto Foreground7=[this](int32 Slot7){
  const auto* Actor7=Wear.IsValidIndex(Slot7)?Wear[Slot7].Get():nullptr;
  const auto* Surface7=Actor7?Cast<UPrimitiveComponent>(Actor7->GetRootComponent()):nullptr;
  return Surface7?int32(Surface7->IsFirstPersonRelevant()):-1;
 };
 // LastRenderTimeOnScreen is a rendering decision, distinct from the
 // component visibility bit. It does not establish final pixel coverage.
 const auto* Arrow7=Wear.IsValidIndex(17)?Wear[17].Get():nullptr;
 const auto* Held7=Arrow7?Cast<UPrimitiveComponent>(Arrow7->GetRootComponent()):nullptr;
 const double HeldScreen7=Held7?double(Held7->GetLastRenderTimeOnScreen()):-1.;
 const double Clock7=double(GetWorld()->GetTimeSeconds());
 for(int32 Side7=0;Side7<5;++Side7){
  const bool Tie7=Side7>=2;
  const auto* Strip7=Tie7?Wear[17].Get():GlowStrips[Side7].Get();
  const auto* Part7=Tie7?NockLines7[Side7-2].Get():
   (Strip7?Cast<UStaticMeshComponent>(Strip7->GetRootComponent()):nullptr);
  if(!Strip7||(Tie7&&(!Part7||Part7->GetOwner()!=Strip7||Part7->GetAttachParent()!=Strip7->GetRootComponent()))){
   ++Failures;
   Report+=TEXT("FAIL missing held bowstring component\n");
   return;
  }
  const UStaticMesh* Mesh7=Part7?Part7->GetStaticMesh():nullptr;
  if(!Mesh7){
   ++Failures;
   Report+=TEXT("FAIL missing strip at exposure\n");
   return;
  }
  const bool Visible7=!Strip7->IsHidden()&&Part7->IsVisible()&&!Part7->bHiddenInGame;
  const auto& World7=Part7->GetComponentTransform();
  const auto Bounds7=Mesh7->GetBoundingBox();
  const FVector Centre7=Bounds7.GetCenter();
  const FVector Half7=Bounds7.GetExtent();
  const FVector Edge7=World7.TransformPosition(Centre7-FVector(0.,0.,Half7.Z));
  const FVector Join7=World7.TransformPosition(Centre7+FVector(0.,0.,Half7.Z));
  const FVector Radius7=World7.GetScale3D().GetAbs()*Half7;
  Lines7+=FString::Printf(TEXT("%d,%llu,%d,%d,%d,%d,%d,%d,%d,%s,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%d\n"),
     int(Frame)-1,(unsigned long long)GFrameCounter,Item44,Side7,int(Visible7),
     int(Part7->IsFirstPersonRelevant()),int(NovaBody6->IsFirstPersonRelevant()),
     Foreground7(3+Item44),(Item44==1||Item44==2)?Foreground7(16+Item44):-1,
     *Mesh7->GetName(),Edge7.X,Edge7.Y,Edge7.Z,Join7.X,Join7.Y,Join7.Z,Radius7.X,Radius7.Y,
     Clock7,double(Part7->GetLastRenderTimeOnScreen()),HeldScreen7,
     int(Tie7&&Held7&&Part7->bUseAttachParentBound&&
         Part7->Bounds.Origin.Equals(Held7->Bounds.Origin,.01)&&Part7->Bounds.BoxExtent.Equals(Held7->Bounds.BoxExtent,.01)));
 }
 if(Frame==Count&&!FFileHelper::SaveStringToFile(Lines7,*(Folder/TEXT("strip7.csv")),
       FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
  ++Failures;
  Report+=TEXT("FAIL writing strip7.csv\n");
 }
}

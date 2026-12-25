// First-person gear dock. Keep the same virtual 1920 x 1080 canvas,
// controls, state and swap direction. Leave the entire lower frame clear.
const float DockTop5=186.f;
const bool Meter5=G->Charging||G->Ammo==0;
const bool Help5=!Meter5&&G->Ammo==G->Budget;
const FLinearColor Warm5(1.f,.43f,.085f),Cool5(.26f,.98f,.95f);
Rect(1506,DockTop5,340,123+(Meter5?60:Help5?65:0),{.0025f,.009f,.014f,.91f});
Rect(1506,DockTop5,48,3,Warm5);
Icon(Item,1557+(1-Alpha)*(Outgoing?-10:10),DockTop5+43,82,
     (1-Alpha)*(Outgoing?-14:18),{1,1,1,Alpha});
Text(Names[Item],1612,DockTop5+12,25,{F.R,F.G,F.B,Alpha});
Text("TAB",1612,DockTop5+50,18,M);
for(int32 I=0;I<4;++I){
 const float Cell5=1678.f+I*41;
 Text(FString::FromInt(I+1),Cell5,DockTop5+48,20,I==Item?Warm5:M,1);
 Rect(Cell5-9,DockTop5+73,18,I==Item?3:1,I==Item?Warm5:M);
}
Rect(1524,DockTop5+85,304,1,{.042f,.102f,.114f});
Text(G->PerspectiveKey().ToString()+TEXT(" / FIRST PERSON"),1524,DockTop5+94,18,F,0,194);
Text(G->Free?FString(TEXT("FREE ++")):FString::Printf(TEXT("LEFT %02d"),G->Ammo),1828,DockTop5+94,19,Cool5,2,94);
if(Meter5){
 Text(G->Ammo==0?G->Versus8?TEXT("RELOADING"):TEXT("SETTLING"):TEXT("RELEASE / LAUNCH   RMB CANCEL"),1524,DockTop5+126,18,F,0,304);
 Rect(1524,DockTop5+159,304,5,M);
 Rect(1524,DockTop5+159,304*G->Power,5,Warm5);
}else if(Help5){
 Text("LMB CHARGE     SPACE JUMP",1524,DockTop5+125,18,F,0,304);
 Text("C FLIGHT CAM   ALT ORBIT",1524,DockTop5+151,18,F,0,304);
}

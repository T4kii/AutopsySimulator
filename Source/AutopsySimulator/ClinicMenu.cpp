#include "ClinicHUD.h"
#include "ClinicAdvisor.inl"
#include "Kismet/KismetSystemLibrary.h"
#include "AutopsySimulatorCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#if WITH_EDITOR
#include "TextureCompiler.h"
#endif
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "AudioDevice.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
constexpr int SlotCount=12;
FString SlotName(int Id) { return FString::Printf(TEXT("NightDesk_%02d"),Id+1); }
const TCHAR* SettingsKeys[]={TEXT("Volume"),TEXT("Look"),TEXT("Hints"),TEXT("Fov"),TEXT("Brightness")};
}
void AClinicHUD::Scan()
{
    Slots.Reset(); Slots.SetNum(SlotCount);
    Order.Reset();
    for (int I=0;I<SlotCount;++I)
    {
        if (!UGameplayStatics::DoesSaveGameExist(SlotName(I),0)) continue;
        Order.Add(I);
        auto* D=Cast<UClinicSave>(UGameplayStatics::LoadGameFromSlot(SlotName(I),0));
        if (D && (D->Version==1 || (D->Version==2 && D->Sites.Num()==20 && D->Edges.Num()==20 && D->Pick>=-1 && D->Pick<10)) && D->Files.Num()==40 && D->Cell>=-8 && D->Cell<=8 &&
            D->Step>=0 && D->Step<=User->Results && !D->Player.ContainsNaN() && !D->Bed.ContainsNaN())
            Slots[I]=D;
    }
    Order.Sort([this](int A,int B){ return (Slots[A]?Slots[A]->Stamp:0)>(Slots[B]?Slots[B]->Stamp:0); });
}
int AClinicHUD::EmptySlot() const
{
    for (int I=0;I<SlotCount;++I) if (!Order.Contains(I)) return I;
    return -1;
}
bool AClinicHUD::Save(int Slot)
{
    if (Slot<0 || Slot>=SlotCount) { Notice=TEXT("存档已满，请先腾出一个位置"); return false; }
    auto* D=NewObject<UClinicSave>();
    D->Version=2; D->Books=User->Books;
    D->Stamp=FDateTime::Now().GetTicks();
    D->Seed=User->CaseSeed;
    D->Cell=User->Cell;
    D->Player=User->GetActorTransform();
    D->View=PlayerOwner->GetControlRotation();
    if (User->Cart.IsValid()) D->Bed=User->Cart->GetActorTransform();
    D->Van=User->VanOpen;
    for (const auto& R:User->Records)
    {
        D->Files.Append({int(R.Filed),R.Choice,R.Tests,R.Flags,R.Toxic});
        D->Done+=R.Filed&&D->Books.Slots[&R-User->Records].Serial!=0;
    }
    if(D->Cell>0 && User->Load.IsValid() && User->TransferTime<0)
        D->Bundle=User->Load->GetActorTransform();
    D->Clear=User->SheetClear;
    if(D->Cell<0 && !D->Clear)
    {
        D->Pull=User->Pull; D->ExitTime=User->SleepTime;
        D->Cloth=User->Nodes; D->Previous=User->LastNodes;
    }
    D->Progress=FVector(User->Cut,User->Spread,User->Lift);
    D->Levels=FVector(User->Pools[0],User->Pools[1],User->Pools[2]);
    D->Inspected=User->Inspected; D->Tissue=User->Tissue; D->Fluid=User->Fluid;
    D->Batch=User->Batch;
    D->Step=User->LabStep;
    D->Exam=User->Examining; D->Lab=User->InLab;
    D->Demo=User->LabDemo;
    D->Motion=User->LabMotion;
    D->Pick=User->Selected; D->Instrument=User->Tool;
    D->InspectPose=User->InspectPose;
    D->Board=User->BoardOut; D->Tray=User->Slide; D->Held=User->Pickup;
    D->Sections=User->Sectioned;
    for(int I=0;I<10;++I)
    {
        D->Edges.Add(User->SectionEdges[2*I]);
        D->Edges.Add(User->SectionEdges[2*I+1]);
        D->Sites.Add(User->CutSites[I]); D->Sites.Add(User->CutAxes[I]);
    }
    if (D->Step==User->Running) D->Remain=FMath::Max(0.,User->LabUntil-GetWorld()->GetTimeSeconds());
    if (!UGameplayStatics::SaveGameToSlot(D,SlotName(Slot),0))
    { Notice=TEXT("写入失败，请检查存储空间"); return false; }
    Active=Slot;
    Slots[Slot]=D;
    Order.Remove(Slot); Order.Insert(Slot,0);
    return true;
}
bool AClinicHUD::Restore(UClinicSave* D)
{
    if (!D) return false;
    User->LabDemo=D->Demo;
    User->Books=FNightBooks{}; User->CaseSeed=D->Seed;
    User->Records[0].Label.Reset();
    User->StartCases();
    auto& B=User->Books;
    if(D->Books.Next){
        if(D->Books.Slots.Num()!=8||D->Books.Offers.Num()!=3||D->Books.Draft.Num()!=27||D->Books.Pending<0||D->Books.Pending>8)return false;
        B=D->Books;
        for(const auto& O:B.Slots)if(O.Kind< -1||O.Kind>4)return false;
        for(const auto& O:B.Offers)if(O.Kind<0||O.Kind>4||O.Prior>=16)return false;
        for(int I=0;I<27;++I)if(!NightAdvisor::Choices[I].IsValidIndex(B.Draft[I]))return false;
    }
    for (int I=0;I<8;++I)
    {
        User->AssignOrder(I);
        auto& R=User->Records[I];
        R.Filed=D->Files[I*5]!=0;
        R.Choice=FMath::Clamp(D->Files[I*5+1],0,2);
        R.Tests=D->Files[I*5+2]; R.Flags=D->Files[I*5+3]; R.Toxic=D->Files[I*5+4];
    }
    if (User->Cart.IsValid()) User->Cart->SetActorTransform(D->Bed);
    User->VanOpen=D->Van;
    if(!D->Books.Next){
        B.Pending=(User->Records[0].Filed||FMath::Abs(D->Cell)==1)?0:1;
        B.Tubes+=12*D->TubePacks;B.Reagents+=10*D->ReagentPacks;
        B.Funds-=60*D->TubePacks+90*D->ReagentPacks;
        for(auto& R:User->Records){
            int N=int(FMath::CountBits64(R.Tests)); B.Reagents-=N; B.Tubes-=int(FMath::CountBits64(R.Tests>>10));B.Funds-=20*N;
            if(R.Filed)B.Funds+=R.Answer==R.Options[R.Choice]?180:70;
        }
        if(D->Cell<0)B.Tubes-=int(FMath::CountBits64(D->Fluid&~(User->Records[-D->Cell-1].Tests>>10)));
        B.Tubes=FMath::Max(0,B.Tubes);B.Reagents=FMath::Max(0,B.Reagents);B.Opening=B.Funds;
    }
    if (!B.Pending && User->VanCase.IsValid())
    { User->VanCase->Destroy(); User->VanCase.Reset(); }
    if (D->Cell)
    {
        if (!User->Cart.IsValid()) return false;
        User->LoadBundle(FMath::Abs(D->Cell));
        if (!User->Load.IsValid()) return false;
        if (D->Cell>0 && D->Version>=2 && !D->Bundle.Equals(FTransform::Identity))
            User->Load->SetActorTransform(D->Bundle);
        if (D->Cell<0)
        {
            if (!User->RevealPatient()) return false;
            User->Cell=D->Cell;
            User->SheetClear=D->Clear;
            if (!D->Clear && !D->Cloth.IsEmpty() && D->Cloth.Num()==User->Nodes.Num() && D->Previous.Num()==D->Cloth.Num())
            {
                User->Pull=D->Pull; User->SleepTime=D->ExitTime;
                User->Nodes=D->Cloth; User->LastNodes=D->Previous;
                User->DrawSheet(false);
            }
            if (D->Clear)
            {
                User->Sheet->SetVisibility(false);
                User->PrepareField();
                if (User->Field.IsEmpty()) return false;
                User->Cut=D->Progress.X; User->Spread=D->Progress.Y; User->Lift=D->Progress.Z;
                User->Lifted=User->Lift>=1;
                User->AutoLift=!User->Lifted && User->Lift>=.1476f;
                for (int I=0;I<3;++I) User->Pools[I]=D->Levels[I];
                User->Inspected=D->Inspected; User->Tissue=D->Tissue; User->Fluid=D->Fluid;
                User->Sectioned=D->Version==1?D->Tissue:D->Sections;
                if(D->Version==2)
                {
                    for(int I=0;I<10;++I)
                    {
                        if(!(D->Sections & (1<<I))) continue;
                        User->Selected=I;
                        User->CutSites[I]=D->Sites[2*I]; User->CutAxes[I]=D->Sites[2*I+1];
                        User->FormSection(D->Edges[2*I],D->Edges[2*I+1]);
                    }
                    User->Selected=D->Pick;
                    User->InspectPose=D->InspectPose;
                    User->Pickup=D->Held; User->BoardOut=D->Board; User->Slide=D->Tray;
                    User->Tool=D->Instrument;
                    User->LabMotion=D->Motion;
                }
                User->Batch=D->Batch; User->LabStep=D->Step;
                if (D->Step==User->Running) User->LabUntil=GetWorld()->GetTimeSeconds()+D->Remain;
                User->RefreshField();
            }
        }
    }
    User->SetActorTransform(D->Player);
    PlayerOwner->SetControlRotation(D->View);
    if (D->Cell<0)
    {
        if(D->Lab)
        {
            User->UpdateLab(0);
            User->ToggleLab();
        }
        else if(D->Exam) User->ToggleExam();
    }
    return true;
}
void AClinicHUD::Archive()
{
    if (!Initialized || Active<0) return;
    if (!Save(Active)) User->VanHint(Notice);
    
}

bool AClinicHUD::AtComputer() const
{
    if(!User || User->Pushing || User->TransferTime>=0 || User->Examining || User->InLab || User->Report || User->Roster || User->ShowTests) return false;
    FVector Eye; FRotator View;
    PlayerOwner->GetPlayerViewPoint(Eye,View);
    for(FVector Screen : {FVector(-698,-598,105),FVector(-730,-53,119)})
    {
        const FVector Delta=Screen-Eye;
        if(Delta.Size()<180 && (Delta.GetSafeNormal()|View.Vector())>.82 && !GetWorld()->LineTraceTestByChannel(Eye,Eye+Delta*.75, ECC_Visibility,FCollisionQueryParams(NAME_None,false,User.Get())) ) return true;
    }
    return false;
}
bool AClinicHUD::MenuInput(FKey Key,EInputEvent Event)
{
    if(Page==Play && Key==EKeys::E && Event==IE_Pressed && AtComputer()){Action=Key;return true;}
    if(Page==Play && Key!=EKeys::P && Key!=EKeys::Escape) return false;
    if(Event==IE_Pressed) Action=Key;
    return Event!=IE_Released;
}
void AClinicHUD::Change(EPage Next)
{
    WindowTab=ScrollLine=0;Scored=false; Page=Next; Index=0; Action=FKey(); Notice.Reset(); Since=FPlatformTime::Seconds();
    const bool Open=Page!=Play && Page!=Travel;
    PlayerOwner->SetPause(Open);
    PlayerOwner->FlushPressedKeys();
    PlayerOwner->SetShowMouseCursor(Open);
    if(Open)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(Mode);
    }
    else PlayerOwner->SetInputMode(FInputModeGameOnly());
}
void AClinicHUD::ApplyPrefs(bool Write)
{
    for(int I=0;I<5;++I)
    {
        if(Write) GConfig->SetInt(TEXT("Clinic"),SettingsKeys[I],Pref[I],GGameUserSettingsIni);
        else GConfig->GetInt(TEXT("Clinic"),SettingsKeys[I],Pref[I],GGameUserSettingsIni);
    }
    if(Write) GConfig->Flush(false,GGameUserSettingsIni);
    if(auto Device=GetWorld()->GetAudioDevice()) Device->SetTransientPrimaryVolume(Pref[0]*.01f);
    User->LookFactor=Pref[1]*.01f;
    User->Hints=Pref[2]!=0;
    User->WalkFov=Pref[3];
    User->LightBias=(Pref[4]-100)*.03f;
}
void AClinicHUD::Run(int Slot)
{
    if(Active>=0)
    {
        Change(Travel);
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Clinic/L_Night"),true,Slot<0?FString():FString::Printf(TEXT("DeskSlot=%d"),Slot));
        return;
    }
    if(!Slots.IsValidIndex(Slot)||!Restore(Slots[Slot])) { Notice=TEXT("无法读取此存档"); return; }
    Active=Slot;
    Change(User->Books.Funds<0?Summary:Play);
}
bool AClinicHUD::Menu()
{
    if(!Canvas || !PlayerOwner) return true;
    if(!Initialized)
    {
        User=Cast<AAutopsySimulatorCharacter>(PlayerOwner->GetPawn());
        if(!User) return true;
        User->StartCases();
        Art=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/Desk0.Desk0"));
        Cover=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/Desk1.Desk1"));
        Dial=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/Dial.Dial"));
        DialOn=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/DialOn.DialOn"));
        Folio=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/Folio.Folio"));
        Ledger=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/Ledger.Ledger"));
        ScriptFace=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Clinic/UI/ScriptFace.ScriptFace"));
#if WITH_EDITOR
        TArray<UTexture*> Textures;
        for(UTexture2D* Asset : {Ledger.Get(),ScriptFace.Get(),Folio.Get(),Dial.Get(),DialOn.Get()})
            if(Asset) Textures.Add(Asset);
        FTextureCompilingManager::Get().FinishCompilation(Textures);
#endif
        Scan(); ApplyPrefs(false); Initialized=true; Change(Home);
        if(const TCHAR* N=GetWorld()->URL.GetOption(TEXT("DeskSlot="),nullptr)) Run(FCString::Atoi(N));
    }
    if(Page==Play)
    {
        if(!Action.IsValid()) return false;
        Change(Action==EKeys::E?Desktop:Pause);
    }
    if(Page==Travel) return true;
    const FKey Key=Action; Action=FKey();
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(S<=0) return true;
    const float X=(Canvas->SizeX-1280*S)/2,Y=(Canvas->SizeY-720*S)/2;
    const FLinearColor Ink(.008,.029,.032),Paper(.9,.81,.61),Gold(.72,.46,.17),Muted(.36,.46,.42),Red(.57,.067,.032);
    auto Box=[&](float A,float B,float W,float H,FLinearColor C){DrawRect(C,X+A*S,Y+B*S,W*S,H*S);};
    auto Label=[&](FString T,float A,float B,float Size,FLinearColor C,float Limit=540)
    {
        PrintInk(T,X+A*S,Y+(B+Size*8)*S,Size*12,C,Limit,false,S);
    };
    if(Page==Desktop || Page==Finance || Page==Supplies || Page==IntakePC || Page==AnalysisPC)
    {
        auto& Bk=User->Books;
        const int Balance=Bk.Funds;
        const FLinearColor Teal(0,.216,.216),Navy(0,0,.216),Gray(.527,.527,.527),Dark(.216,.216,.216),White(1,1,1),Black(0,0,0);
        const EPage Apps[]={IntakePC,AnalysisPC,Finance,Supplies};
        const TCHAR* Names[]={TEXT("遗体接收系统"),TEXT("死因辅助分析"),TEXT("财务管理"),TEXT("物资采购"),TEXT("办公桌面")};
        int App=4;
        for(int I=0;I<4;++I) if(Page==Apps[I]) App=I;
        float U=-1,V=-1;
        if(PlayerOwner->GetMousePosition(U,V)){U=(U-X)/S; V=(V-Y)/S;}
        auto Over=[&](int L,int B,int W,int H){return U>=L && U<L+W && V>=B && V<B+H;};
        auto Txt=[&](FString Msg,int L,int B,FLinearColor Color,int Max=450,bool Center=false){PrintInk(Msg,X+L*S,Y+B*S,19,Color,Max,Center,S);};
        auto Rim=[&](int L,int B,int W,int H,bool In=false)
        {
            Box(L,B,W,H,In?White:Black); Box(L,B,W-2,H-2,In?Dark:White);
            Box(L+2,B+2,W-4,H-4,In?Black:Dark); Box(L+3,B+3,W-6,H-6,Gray);
        };
        auto Icon=[&](int I,int L,int B,int D)
        {
            Box(L+D,B+D,8*D,8*D,Ink);Box(L,B,8*D,8*D,Paper);Box(L+D,B+D,6*D,D,Navy);
            if(I==3){Box(L+D,B+3*D,6*D,4*D,FLinearColor(.45,.19,.06));Box(L+3*D,B+3*D,2*D,2*D,Gold);}
            if(I==2)Box(L+2*D,B+3*D,D,4*D,Teal);
            for(int J=0;J<3;++J)
            {
                if(I==1)Box(L+(1+2*J)*D,B+(6-J)*D,D,(J+1)*D,Teal);
                if(I==0||I==2)Box(L+(I?4:1)*D,B+(3+J)*D,(I?2:6-J)*D,D/2,Dark);
            }
        };
        const bool Click=Key==EKeys::LeftMouseButton, Ok=Key==EKeys::Enter;
        const bool Close=Key==EKeys::Escape||Key==EKeys::BackSpace||Key==EKeys::RightMouseButton;
        DrawRect(Teal,0,0,Canvas->SizeX,Canvas->SizeY);
        if(Key==EKeys::E || (Click&&Over(6,672,108,41))){Change(Play);return true;}
        if(Close || (Click&&App<4&&Over(1001,100,35,30))){Change(App==4?Play:Desktop);return true;}
        if(Page==Desktop)
        {
            if(Key==EKeys::Up||Key==EKeys::Down) Index^=1;
            if(Key==EKeys::Left||Key==EKeys::Right) Index^=2;
            for(int I=0;I<4;++I)
            {
                const int L=54+197*(I/2),B=76+141*(I%2);
                const bool Hot=Over(L,B,177,120);
                if(Hot)Box(L,B,177,120,FLinearColor(0,.11,.15));
                Icon(I,L+64,B+17,5);
                if(Index==I)Box(L+15,B+72,147,30,Navy);
                Txt(Names[I],L+88,B+87,White,166,true);
                if(Hot&&Click){Change(Apps[I]);return true;}
            }
            if(Ok){Change(Apps[Index]);return true;}
            Rim(754,438,459,126);Box(759,443,449,28,Navy);
            Txt(TEXT("夜班值守"),772,457,White);
            Txt(Bk.Rank(),772,496,Black);
            Txt(Bk.Minutes>=360?TEXT("停止开案，请日结"):Bk.Minutes>=300?TEXT("加班中，每满半小时 50 元"):Bk.Minutes>=270?TEXT("已停止接单"):TEXT("02:30 停接单    03:00 日结    E 离开"),772,534,Navy);
        }
        else
        {
            Rim(230,90,820,480);Box(236,96,808,38,Navy);Icon(App,247,103,3);
            Txt(Names[App],276,115,White);Rim(1001,100,35,30);Txt(TEXT("×"),1018,115,Black,30,true);
            Rim(253,157,774,344,true); Box(257,161,766,336,White);
            auto Button=[&](int L,int B,int W,const FString& Name,bool Selected=false){
                const bool Hot=Over(L,B,W,33);
                Rim(L,B,W,33,Selected||Hot);
                Txt(Name,L+W/2,B+17,Selected?Navy:Black,W-8,true);
                return Hot&&Click;
            };
            auto Navigate=[&](int N){
                if(Key==EKeys::Up||Key==EKeys::Down)Index=(Index+N+(Key==EKeys::Up?-1:1))%N;
            };
            auto Lines=[&](const TArray<FString>& Log){
                if(Key==EKeys::Up||Key==EKeys::Down)ScrollLine+=Key==EKeys::Up?1:-1;
                if(Button(924,206,78,TEXT("上页")))ScrollLine+=7;
                if(Button(924,248,78,TEXT("下页")))ScrollLine-=7;
                ScrollLine=FMath::Clamp(ScrollLine,0,FMath::Max(0,Log.Num()-7));
                if(Log.IsEmpty())Txt(TEXT("暂无记录"),276,250,Dark);
                for(int I=0;I<7&&Log.Num()>I+ScrollLine;++I)Txt(Log[Log.Num()-1-I-ScrollLine],276,230+I*36,Black,628);
            };
            TOptional<FNightBooks> Before;
            bool Dirty=false;
            int Replace=-1;
            if(App==0)
            {
                if(Button(273,168,148,TEXT("候选委托"),!WindowTab)){WindowTab=Index=0;Notice.Reset();}
                if(Button(432,168,148,TEXT("在册案件"),WindowTab!=0)){WindowTab=1;Index=0;}
                Txt(Bk.Rank(),613,185,Navy);
                if(WindowTab){
                    Navigate(8);
                    for(int I=0;I<8;++I){
                        const auto& R=User->Records[I];const int B=222+32*I;
                        if(Click&&Over(260,B-15,760,31))Index=I;
                        if(Index==I)Box(260,B-15,760,31,Navy);
                        Txt(R.Label,275,B,Index==I?White:Black,395);
                        Txt(R.Filed?TEXT("空柜"):Bk.Pending==I+1?TEXT("待接收"):FMath::Abs(User->Cell)==I+1?TEXT("检查中"):TEXT("在库"),681,B,Index==I?White:Black);
                        Txt(Bk.Slots[I].Description().Mid(11),786,B,Index==I?White:Navy,227);
                        if(Index==I)Notice=Bk.Slots[I].Goal();
                    }
                }else{
                    Navigate(3);
                    int Free=-1;
                    for(int I=0;I<8;++I)if(User->Records[I].Filed){Free=I;break;}
                    for(int I=0;I<3;++I){
                        const auto O=Bk.Offers[I];const int B=229+I*78;
                        Txt(O.Description(),276,B,Navy,420);
                        Txt(O.Goal()+(O.Prior>=0?FString(TEXT("   原意见 "))+NightAdvisor::Causes[O.Prior]:FString()),276,B+30,Black,497);
                        const bool Accept=Button(789,B,98,TEXT("接收"),Index==I)||(Ok&&Index==I);
                        if(Accept||Button(899,B,98,TEXT("拒绝"))){
                            Index=I;
                            if(Bk.Minutes>=270)Notice=TEXT("02:30 已停止接单");
                            else if(User->Cell||Bk.Pending)Notice=TEXT("请先完成当前委托或送回原柜");
                            else if(Free<0)Notice=TEXT("没有空柜，请先归档");
                            else if(!Accept&&Bk.Stars()<2)Notice=TEXT("二星后可拒绝委托");
                            
                            else{
                                Before=Bk;
                                if(Accept&&!User->Dispatch(Free)){Notice=TEXT("转运车不可用");continue;}
                                if(Accept){Replace=Free;Bk.Slots[Free]=O;Notice=FString::Printf(TEXT("已送达转运车，预留 C-%02d"),Free+1);}
                                else Notice=TEXT("已更换委托");
                                Bk.Roll(I);Dirty=true;
                            }
                        }
                    }
                    Txt(Bk.Pending?TEXT("请在准备室车尾接收，送回预留柜或直接开案"):TEXT("02:30 停止接单    04:00 停止开案"),276,474,Navy,726);
                }
            }
            else if(App==1)
            {
                using namespace NightAdvisor;
                if(User->Cell>=0)Txt(TEXT("请先将案件送上检查台，再回来录入检验结果"),640,320,Navy,710,true);
                else{
                    const auto& R=User->Records[-User->Cell-1];
                    for(int I=0;I<3;++I)if(Button(265+I*133,166,128,FString::Printf(TEXT("录入 %d / 3"),I+1),I==WindowTab)){WindowTab=I;Index=0;}
                    Navigate(9);
                    Txt(TEXT("↑ ↓ 选择    ← → 更改    Enter 分析"),270,222,Navy);
                    for(int J=0;J<9;++J){
                        const int I=WindowTab*9+J,B=252+J*28;
                        const bool Hit=Click&&Over(260,B-13,405,26);
                        if(Hit)Index=J;
                        auto& Pick=Bk.Draft[I];
                        const int N=Choices[I].Num();
                        if(Hit||(Index==J&&(Key==EKeys::Left||Key==EKeys::Right))){
                            Pick=(Pick+N+(Key==EKeys::Left||(Hit&&U<384)?-1:1))%N;Scored=false;
                        }
                        if(Index==J)Box(260,B-13,406,26,Navy);
                        Txt(Fields[I],267,B,Index==J?White:Navy,77);
                        Txt(Choices[I][Pick],385,B,Index==J?White:Black,277);
                    }
                    if(Button(680,168,99,TEXT("来源")))Scored=false;
                    if(Button(788,168,99,TEXT("清空"))){Bk.Draft.Init(0,27);Scored=false;}
                    if(Button(895,168,113,TEXT("分析"))||Ok)Scored=true;
                    TArray<FString> ReportLines;
                    if(Scored)ReportLines=Analyze(Bk.Draft);
                    else{
                        ReportLines.Add(FString::Printf(TEXT("#%06d   已检结果"),R.Serial));
                        for(int I=0;I<10;++I){
                            const int Bit=1<<I;
                            if(R.Tests&Bit)ReportLines.Add(FString(Fields[I])+TEXT("  ")+(Choices[I][Evidence[R.Answer][I]]));
                            if(R.Tests&(Bit<<10))ReportLines.Add(FString(Fields[I])+(R.Toxic&(Bit<<10)?TEXT("液  有毒物质"):TEXT("液  阴性")));
                        }
                    }
                    if(ReportLines.Num()>11&&Button(780,459,209,TEXT("切换结果页")))ScrollLine=(ScrollLine+10)%(((ReportLines.Num()+9)/10)*10);
                    if(ReportLines.Num()<=11)ScrollLine=0;
                    for(int I=0;I<(ReportLines.Num()>11?10:11)&&I+ScrollLine<ReportLines.Num();++I)Txt(ReportLines[I+ScrollLine],683,222+I*24,Navy,325);
                    Notice=TEXT("仅供游戏推理参考    点击结果切换，点击器官名反向切换");
                }
            }
            else if(App==2)
            {
                const TCHAR* Tabs[]={TEXT("本日收支"),TEXT("流水"),TEXT("历史"),TEXT("结束营业")};
                for(int I=0;I<4;++I)if(Button(272+I*180,167,166,Tabs[I],WindowTab==I)){WindowTab=I;ScrollLine=0;Notice.Reset();}
                if(WindowTab==1||WindowTab==2)Lines(WindowTab==1?Bk.Journal:Bk.History);
                else{
                    const int Net=Bk.Funds-370-Bk.Overtime();
                    Txt(FString::Printf(TEXT("期初 %d     收入 %d     检测 %d     采购 %d"),Bk.Opening,Bk.Income,Bk.LabCost,Bk.Opening+Bk.Income-Bk.Funds-Bk.LabCost),278,228,Black,718);
                    Txt(FString::Printf(TEXT("完成 %d     相符 %d     变动 %+d      %s"),Bk.Completed,Bk.Correct,Bk.Delta,*Bk.Rank()),278,266,Navy,720);
                    Txt(TEXT("租金 150    水电 80    冷藏 60    废物处理 50    维护 30"),278,308,Black,717);
                    Txt(FString::Printf(TEXT("加班费 %d     净收入 %+d     日结后余额 %d 元"),Bk.Overtime(),Net-Bk.Opening,Net),278,348,Net<0?Red:Navy,725);
                    Txt(Net<0?TEXT("确认日结后将停业"):TEXT("03:00 起每满半小时收取加班费 50 元"),278,397,Net<0?Red:Black);
                    if(WindowTab==3&&Button(727,434,263,TEXT("确认日结"))){
                        if(User->Cell||Bk.Pending)Notice=TEXT("请先归档或入柜，并完成车内接收");
                        else{Before=Bk;Bk.Close();Dirty=true;WindowTab=0;Notice=TEXT("结算成功，已开始下一夜");}
                    }
                }
            }
            else
            {
                Navigate(4);
                const TCHAR* Items[]={TEXT("标本试管"),TEXT("检测试剂"),TEXT("快速检测模块"),TEXT("吸引器升级")};
                const TCHAR* Notes[]={TEXT("每盒 12 支"),TEXT("每盒 10 份"),TEXT("液检 6 秒，每管计 5 分钟"),TEXT("吸力 +55%，每案减 5 分钟")};
                const int Prices[]={60,90,420,280};
                Txt(TEXT("耗材与设备"),278,184,Navy);
                for(int I=0;I<4;++I){
                    const int B=242+I*63;
                    Txt(Items[I],278,B,Black);
                    Txt(I<2?FString::FromInt(I?Bk.Reagents:Bk.Tubes):(I==2?Bk.Fast:Bk.Pump)?TEXT("已装"):TEXT("未装"),425,B,Navy);
                    Txt(Notes[I],495,B,Black,248);
                    Txt(FString::Printf(TEXT("%d 元"),Prices[I]),764,B,Black);
                    if(Button(871,B-16,126,TEXT("采购"),I==Index)||(Ok&&Index==I)){
                        Before=Bk;Index=I;Notice=Bk.Buy(I);Dirty=Bk.Funds!=Before->Funds;
                    }
                }
            }
            if(Dirty){
                auto Old=User->Records[FMath::Max(Replace,0)];
                if(Replace>=0)User->AssignOrder(Replace);
                if(Active>=0&&!Save(Active)){
                    Bk=Before.GetValue();
                    if(Replace>=0){User->Records[Replace]=Old;User->VanCase->Destroy();User->VanCase.Reset();}
                    Notice=TEXT("保存失败，本次操作已撤销");
                }else if(Bk.Funds<0){Change(Summary);return true;}
            }
            Txt(Notice,265,534,Navy,605);
            Rim(898,515,123,39,Over(898,515,123,39));Txt(TEXT("关闭"),960,535,Black,115,true);
            if(Click&&Over(898,515,123,39)){Change(Desktop);return true;}
        }
        Rim(-3,665,1286,60);Rim(6,672,108,41);Icon(1,17,682,2);Txt(TEXT("系统"),47,693,Black);
        Rim(126,673,272,38,App!=4);Txt(Names[App],139,692,Black);
        Rim(684,673,161,38,true);Txt(FString::Printf(TEXT("营业第 %d 天"),Bk.Day),764,692,Navy,150,true);
        Rim(851,673,286,38,true);Txt(FString::Printf(TEXT("运营经费    %d 元"),Balance),866,692,Navy);
        Rim(1143,673,122,38,true);Txt(Bk.Time(),1204,692,Black,110,true);
        return true;
    }
    DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
    auto* BG=Page==Home?Cover.Get():Art.Get();
    if(BG) DrawTexture(BG,X,Y,1280*S,720*S,0,0,1,1);
    const double T=FPlatformTime::Seconds();
    const float A=T*.13;
    Box(919+207*FMath::Cos(A),346+207*FMath::Sin(A),5,5,Gold);
    struct FRow { FString Name,Tip; int Cmd; bool Enabled; };
    TArray<FRow> Rows;
    auto Row=[&](FString Name,int Cmd,FString Tip=FString(),bool Enabled=true){Rows.Add({Name,Tip,Cmd,Enabled});};
    FString Title,Tag=TEXT("N I G H T    /    0 1");
    float Top=240,W=325,Stride=63;
    EPage Back=Active<0?Home:Pause;
    switch(Page)
    {
    case Home:
        Title=TEXT("验尸官模拟器"); Tag=TEXT("C O R O N E R    S I M U L A T O R");
        Row(TEXT("新游戏"),1,TEXT("以一份新档案开始值班"));
        Row(TEXT("继续游戏"),2,TEXT("接续最近一次保存的进度"),Order.Num() && Slots[Order[0]]);
        Row(TEXT("读取存档"),3,TEXT("查阅或整理值班档案"));
        Row(TEXT("设置"),4,TEXT("声音、视角与操作提示"));
        Row(TEXT("退出"),5,TEXT("关闭游戏")); break;
    case Pause:
        Title=TEXT("游戏暂停"); Stride=55;
        Row(TEXT("继续游戏"),6); Row(TEXT("保存游戏"),7); Row(TEXT("读取存档"),3);
        Row(TEXT("设置"),4); Row(TEXT("操作指南"),8); Row(TEXT("返回主菜单"),9,TEXT("保存当前进度并返回")); break;
    case Opening: case Help: case Summary:
    {
        Title=Page==Opening?TEXT("接手之夜"):Page==Help?TEXT("操作指南"):TEXT("鉴定所停业");
        TArray<FString> Lines;
        if(Page==Opening)
            Lines={TEXT("上个月，老板扔下钥匙，走了。"),TEXT("你在这家私人鉴定所做了多年解剖师。"),TEXT("眼看它就要倒闭，你掏出积蓄，盘下了这里。"),TEXT("冷藏室的灯管还在闪，办公室里压着几份委托。"),TEXT("今晚起，得靠你让这里重新运转。")};
        else if(Page==Help)
            Lines={TEXT("W A S D    移动       E    交互、停放推床、移动桌板"),TEXT("F    进入或离开检查与化验视角"),TEXT("长按 Q    器械圆盘       鼠标左键    操作或拖动"),TEXT("G    柜位记录       R    化验结果       Tab    复核"),TEXT("↑ ↓    切换选项       Enter    归档       P    暂停")};
        else
        {
            
            Lines={TEXT("日结后余额为负，鉴定所已停业。"),FString::Printf(TEXT("最终余额   %d 元"),User->Books.Funds),TEXT("天亮了。把钥匙收好。")};
        }
        for(int I=0;I<Lines.Num();++I) Label(Lines[I],84,249+I*39,1.5,Paper,550);
        Top=463;
        if(Page==Opening) Row(TEXT("开始值班"),10);
        
        Row(Page==Summary?TEXT("返回主菜单"):TEXT("返回"),Page==Summary?9:0); break;
    }
    case Settings:
    {
        Title=TEXT("设置"); Stride=49; W=425;
        const TCHAR* Names[]={TEXT("主音量"),TEXT("行走视角灵敏度"),TEXT("场景提示"),TEXT("行走视野"),TEXT("亮度")};
        for(int I=0;I<5;++I) Row(FString(Names[I])+TEXT("     ·     ")+(I==2?FString(Pref[I]?TEXT("开"):TEXT("关")):FString::FromInt(Pref[I])+(I==3?TEXT("°"):TEXT("%"))),20+I,TEXT("←  →  调整    ·    点击左半侧减少，右半侧增加"));
        Row(TEXT("恢复默认"),25); Row(TEXT("返回"),0); break;
    }
    case LoadList: case SaveList:
        Title=Page==SaveList?TEXT("保存游戏"):TEXT("读取存档"); W=490; Stride=47;
        Tag=FString::Printf(TEXT("A R C H I V E    /    %02d   —   03"),Offset/4+1);
        for(int I=Offset;I<Offset+4;++I)
        {
            auto* D=Slots[I].Get();
            FString Info=D?FDateTime(D->Stamp).ToString(TEXT("%Y.%m.%d    %H:%M"))+FString::Printf(TEXT("  第 %d 天  %d 元"),D->Books.Day,D->Books.Next?D->Books.Funds:1000):Order.Contains(I)?TEXT("无法读取"):TEXT("空白档案");
            Row(FString::Printf(TEXT("%02d     "),I+1)+Info,100+I,I==Active?TEXT("当前档案"):TEXT("Delete  删除所选存档"),Page==SaveList||Order.Contains(I));
        }
        Row(TEXT("上一页"),12,{},Offset>0); Row(TEXT("下一页"),13,{},Offset<8); Row(TEXT("返回"),0); break;
    case Confirm:
        Title=TEXT("请确认"); Back=Parent;
        Label(Pending<0?TEXT("确定退出游戏？"):FString::Printf(TEXT("%s第 %02d 号档案？"),Erase?TEXT("永久删除"):Parent==SaveList?TEXT("覆盖"):TEXT("放弃未保存进度并读取"),Pending+1),84,255,1.6,Paper);
        Top=334; Row(TEXT("取消"),0); Row(TEXT("确认"),14); break;
    default: break;
    }
    Label(Tag,84,62,1.15,Gold);
    if(Page!=Home||!BG) Label(Title,80,110,3.65,Paper);
    Box(84,211,W,1,Gold);
    float MX=0,MY=0;
    const bool Mouse=PlayerOwner->GetMousePosition(MX,MY);
    const FVector2D Pos((MX-X)/S,(MY-Y)/S);
    const bool Click=Key==EKeys::LeftMouseButton;
    int Hit=-1;
    for(int I=0;I<Rows.Num();++I)
        if(Mouse && Pos.X>=84 && Pos.X<=84+W && Pos.Y>=Top+I*Stride && Pos.Y<Top+(I+1)*Stride-5) Hit=I;
    if(Hit>=0 && (Click || !LastMouse.Equals(Pos))) Index=Hit;
    LastMouse=Pos;
    if(Key==EKeys::Up||Key==EKeys::Down) Index=(Index+Rows.Num()+(Key==EKeys::Up?-1:1))%Rows.Num();
    for(int I=0;I<Rows.Num();++I)
    {
        const bool Sel=Index==I;
        const float B=Top+I*Stride;
        DrawTexture(Folio,X+84*S,Y+B*S,W*S,(Stride-5)*S,0,(Sel?640:520)/1024.f,400/1024.f,120/1024.f);
        if(Page==Settings && I<5)
        {
            const int Low[]={0,20,0,65,50},High[]={100,200,1,115,150};
            const float Amount=FMath::Clamp(float(Pref[I]-Low[I])/(High[I]-Low[I]),0.f,1.f);
            Box(358,B+20,100,3,Muted);
            Box(358,B+20,100*Amount,3,Sel?Red:Gold);
            Box(356+100*Amount,B+16,5,11,Sel?Ink:Paper);
        }
        Box(84,B,Sel?5:1,Stride-5,Sel?Red:Muted);
        Label(Rows[I].Name,106,B+Stride*.5-15,1.65,Rows[I].Enabled?(Sel?Ink:Paper):Muted,Page==Settings && I<5?235:W-76);

    }
    Label(Notice.IsEmpty()?Rows[Index].Tip:Notice,84,601,1.24,Paper);
    Label(TEXT("↑ ↓   选择      ENTER   确认      BACKSPACE   返回"),84,636,1.05,Gold);
    if(Key==EKeys::BackSpace||Key==EKeys::Escape||Key==EKeys::RightMouseButton||Key==EKeys::P)
    { if(Page!=Summary){Change(Page==Pause?Play:Back);} return true; }
    const int C=Rows[Index].Cmd;
    if(Key==EKeys::Delete && C>=100 && Order.Contains(C-100))
    {
        if(C-100==Active){ Notice=TEXT("当前档案正在使用"); return true; }
        Parent=Page; Pending=C-100; Erase=true; Change(Confirm); return true;
    }
    if(!Rows[Index].Enabled || !(Key==EKeys::Enter || (Click && Hit>=0) || (Page==Settings && C>=20 && C<25 && (Key==EKeys::Left||Key==EKeys::Right)))) return true;
    switch(C)
    {
    case 0: Change(Back); break;
    case 1: Change(Opening); break;
    case 2: Run(Order[0]); break;
    case 3: case 7: Offset=0; Change(C==3?LoadList:SaveList); break;
    case 4: Change(Settings); break;
    case 5: Pending=-1; Parent=Home; Change(Confirm); break;
    case 6: Change(Play); break;
    case 8: Change(Help); break;
    case 9: if(Save(Active)) Run(-1); break;
    case 10:
    {
        const int Slot=EmptySlot();
        if(Slot<0){Notice=TEXT("存档已满，请先腾出一个位置");break;}
        auto& B=User->Books;
        const int Occupied=4+User->CaseSeed%3;
        B.Pending=User->VanCase.IsValid()?1:0;
        for(int I=0;I<8;++I){
            auto& O=B.Slots[I]; O.Kind=0;O.Fee=200+User->Records[I].Serial%151;
            User->Records[I].Filed=I>=Occupied+(B.Pending?1:0);
            O.Serial=User->Records[I].Filed?0:User->Records[I].Serial;
        }
        if(Save(Slot))Change(Play);
        break;
    }
    case 11: User->Roster=true; Change(Play); break;
    case 12: case 13: Offset+=C==12?-4:4; Change(Page); break;
    case 14:
        if(Pending<0) UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
        else if(Erase)
        {
            if(UGameplayStatics::DeleteGameInSlot(SlotName(Pending),0)){ Scan(); Change(Parent); }
            else Notice=TEXT("删除失败");
        }
        else if(Parent==LoadList) Run(Pending);
        else if(Save(Pending)){ Change(Pause); Notice=TEXT("进度已保存"); }
        break;
    case 25: Pref[0]=85;Pref[1]=100;Pref[2]=1;Pref[3]=90;Pref[4]=100;ApplyPrefs(true); break;
    default:
        if(C>=100)
        {
            Pending=C-100; Parent=Page; Erase=false;
            if(Page==LoadList && !Slots[Pending]) Notice=TEXT("无法读取此档案");
            else if(Page==LoadList && Active<0) Run(Pending);
            else if(Order.Contains(Pending)) Change(Confirm);
            else if(Save(Pending)){ Change(Pause); Notice=TEXT("进度已保存"); }
        }
        else
        {
            const int Lo[]={0,20,0,65,50},Hi[]={100,200,1,115,150};
            int I=C-20;
            int Delta=Key==EKeys::Left || (Click && Pos.X<84+W/2)?-5:5;
            Pref[I]=I==2?!Pref[I]:FMath::Clamp(Pref[I]+Delta,Lo[I],Hi[I]);
            ApplyPrefs(true);
        }
    }
    return true;
}


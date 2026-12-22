#include "ClinicHUD.h"
#include "Components/StaticMeshComponent.h"
#include "AutopsySimulatorCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
struct FCaseText { const TCHAR* Cause; const TCHAR* Review; };
const FCaseText Catalog[]={
    {TEXT("心源性猝死"),TEXT("复核发现心肌损害，与终末心律记录相符。")},
    {TEXT("急性肺部事件"),TEXT("复核发现肺内病变，与急救记录中的呼吸衰竭相符。")},
    {TEXT("急性胰腺炎并发症"),TEXT("复核发现胰腺广泛出血坏死，周围组织也受累。")},
    {TEXT("中毒"),TEXT("复核时，胃内容物和胃外样本均检出「有毒物质」，支持中毒。")},
    {TEXT("胃溃疡大出血"),TEXT("胃壁凹陷处有血凝块，小肠内见血性物，支持胃部大量出血。")},
    {TEXT("胃穿孔并发腹膜炎"),TEXT("复核发现胃壁有全层破口，腹腔内数处器官表面附浑浊絮状物。")},
    {TEXT("急性肝衰竭"),TEXT("复核发现大片肝细胞崩解，胃黏膜多发出血点与急性失代偿相符。")},
    {TEXT("肝硬化并发症"),TEXT("肝内纤维隔包围粗大结节，脾脏增大淤血，与慢性肝病并发症相符。")},
    {TEXT("严重肾衰竭"),TEXT("双肾小管广泛受损，肺部水肿与肾脏功能严重受损相符。")},
    {TEXT("小肠梗阻"),TEXT("小肠在同一处由扩张骤转塌陷，胃腔也扩张，支持内容物通过受阻。")},
    {TEXT("肠道缺血坏死"),TEXT("发黑的小肠与邻近血管阻塞的位置相符，邻近结肠壁也出现斑片苍白。")},
    {TEXT("重症结肠炎"),TEXT("大片溃损和浑浊渗出集中在结肠，小肠黏膜仅轻度水肿。")},
    {TEXT("重症心肌炎"),TEXT("心肌坏死区伴密集炎细胞浸润，肺部同时出现水肿。")},
    {TEXT("胃内容物误吸窒息"),TEXT("多处气道内食物残渣形成堵塞，胃内也有食物积留。")},
    {TEXT("肾盂肾炎并发脓毒症"),TEXT("右肾可见化脓性病灶，结合本案复核确认感染已累及全身。")},
    {TEXT("脾破裂大出血"),TEXT("脾包膜破裂并伴大片出血，小肠外侧也有血迹。")},
};
static const FString FAMILY = TEXT("陈林黄王张周李刘孙徐罗许丁范梁赵杨吴胡郑沈何谭马曹高蒋袁唐邓苏韩谢吕方顾钱严姚杜钟秦宋贺姜冯潘程陆邱曾江彭叶汪");
static const FString M_FIRST = TEXT("浩文思俊嘉明子泽宇志家承远景铭清书睿海信晨启哲梓安新博星凯卓天");
static const FString M_LAST = TEXT("杰昊航诚文峰远宁洋泽然明辉宇阳涛霖青川轩辰博华彦凯恒伟扬成安涵");
static const FString F_FIRST = TEXT("若心思雨诗静依清安嘉梦雅语婉敏晓宁子欣舒雪佳晨沐悦知云书可映予");
static const FString F_LAST = TEXT("欣涵琪宁晴桐岚悦华萱雪妍静琳文月兰薇彤然雯青怡仪佳敏雅瑶洁雨南");
}
void AAutopsySimulatorCharacter::StartCases()
{
    if (!Records[0].Label.IsEmpty()) return;
    if (!CaseSeed) CaseSeed=FMath::RandRange(1,MAX_int32-1);
    FRandomStream R(CaseSeed);
    auto Pick=[&](const FString& Pool){ return Pool.Mid(R.RandRange(0,Pool.Len()-1),1); };
    const int32 Base=R.RandRange(100000,999991);
    Books.Init(Base);
    TArray<int32> Pool;
    for (int32 i=0;i<16;++i) Pool.Add(i);
    for (int32 i=0;i<8;++i)
    {
        auto& Rec=Records[i];
        const int32 Roll=R.RandRange(1,100);
        const int32 Age=Roll<=8?R.RandRange(10,17):Roll<=40?R.RandRange(18,30):Roll<=60?R.RandRange(31,40):Roll<=77?R.RandRange(41,50):Roll<=90?R.RandRange(51,60):R.RandRange(61,70);
        const bool Female=R.RandRange(0,1)!=0;
        FString Person=Pick(FAMILY);
        if (R.FRand()>.16f) Person+=Pick(Female?F_FIRST:M_FIRST);
        Person+=Pick(Female?F_LAST:M_LAST);
        Rec.Serial=Base+i;
        Rec.Age=Age;
        Rec.Female=Female;
        Rec.Label=FString::Printf(TEXT("C-%02d     #%06d     %s    %s    %d 岁"),i+1,Base+i,*Person,Female?TEXT("女"):TEXT("男"),Age);
        Pool.Swap(i,R.RandRange(i,15));
        Rec.Answer=Pool[i];
        Rec.Options[0]=Rec.Answer;
        for (int32 j=1;j<3;++j)
            do { Rec.Options[j]=R.RandRange(0,15); }
            while (Rec.Options[j]==Rec.Answer || (j==2 && Rec.Options[j]==Rec.Options[1]));
        Swap(Rec.Options[0],Rec.Options[R.RandRange(0,2)]);
    }
}
void AAutopsySimulatorCharacter::AssignOrder(int I)
{
    const auto& O=Books.Slots[I];
    auto& Rec=Records[I];
    if(!O.Serial||Rec.Serial==O.Serial)return;
    Rec=FRecord{};
    FRandomStream R(O.Serial);
    Rec.Serial=O.Serial;Rec.Female=R.RandRange(0,1)!=0;Rec.Age=R.RandRange(18,78);
    auto Pick=[&](const FString& S){return S.Mid(R.RandRange(0,S.Len()-1),1);};
    FString Person=Pick(FAMILY);Person+=Pick(Rec.Female?F_FIRST:M_FIRST);Person+=Pick(Rec.Female?F_LAST:M_LAST);
    Rec.Label=FString::Printf(TEXT("C-%02d     #%06d     %s    %s    %d 岁"),I+1,O.Serial,*Person,Rec.Female?TEXT("女"):TEXT("男"),Rec.Age);
    Rec.Answer=R.RandRange(0,15);
    Rec.Options[0]=Rec.Answer;Rec.Options[1]=(Rec.Answer+R.RandRange(1,7))%16;
    Rec.Options[2]=(Rec.Answer+R.RandRange(8,15))%16;
    Swap(Rec.Options[0],Rec.Options[R.RandRange(0,2)]);
}
bool AAutopsySimulatorCharacter::AtTable() const
{
    return Cell<0 && Load.IsValid() && FVector::Dist2D(GetActorLocation(),Load->GetActorLocation())<250;
}
void AAutopsySimulatorCharacter::ToggleTests()
{
    if (Roster || (Report && Cell<0)) ShowTests=!ShowTests;
}
void AAutopsySimulatorCharacter::ToggleRoster(){ if (Examining || InLab) return; ShowTests=false; Report=false; Roster=!Roster; }
void AAutopsySimulatorCharacter::ReadReport(){ if (InLab) return; if (Examining) ToggleExam(); ShowTests=false; Roster=false; Report=AtTable() && !Report; }
void AAutopsySimulatorCharacter::NextChoice(){ if (InLab || ShowTests) return; if (Roster) { FileIndex=(FileIndex+1)%8; return; } if (Examining) { CycleOrgan(1); return; } if (Report && Cell<0) { auto& I=Records[-Cell-1].Choice; I=(I+1)%3; } }
void AAutopsySimulatorCharacter::PrevChoice(){ if (InLab || ShowTests) return; if (Roster) { FileIndex=(FileIndex+7)%8; return; } if (Examining) { CycleOrgan(-1); return; } if (Report && Cell<0) { auto& I=Records[-Cell-1].Choice; I=(I+2)%3; } }
void AAutopsySimulatorCharacter::FileReport()
{
    if (Cell>=0 || ShowTests || LabStep==Running || LabStep==Pressing || !Report || !AtTable() || !ReadyToFile()) return;
    auto& Rec=Records[-Cell-1];
    if(Rec.Filed)return;
    const int Pay=Books.Settle(-Cell-1,Tissue,Fluid,Rec.Tests,Rec.Answer==Rec.Options[Rec.Choice]);
    Rec.Filed=true;
    Receipt=FString(Rec.Answer==Rec.Options[Rec.Choice]?TEXT("判断相符    ·    "):TEXT("判断有误    ·    复核为 "))+Catalog[Rec.Answer].Cause;
    Books.Journal.Add(Rec.Label+TEXT("    ")+Catalog[Rec.Answer].Review);
    Receipt+=FString::Printf(TEXT("  +%d 元"),Pay);
    ReceiptUntil=GetWorld()->GetTimeSeconds()+6;
    ResetSample();
    Tissue=Fluid=Sectioned=Batch=LabStep=0; LabUntil=LabMotion=0; LabDrag=false; AutoLift=false;
    SampleBoard.Reset();
    Tank.Reset(); SkinSurface.Reset(); Water.Reset(); SkinRest.Reset(); SkinNormal.Reset();
    for (int I=0;I<3;++I) { Pools[I]=1; }
    for (auto& Patch:Sections) Patch.Reset();
    Field.Reset();
    PatientBody.Reset();
    Sheet.Reset();
    Nodes.Reset(); LastNodes.Reset(); Springs.Reset(); Faces.Reset(); ClothColors.Reset();
    SleepTime=Accum=0;
    Pull=Overhead=Closeup=0;
    WaitRelease=false;
    SheetClear=false;
    Examining=Lifted=false;
    Cut=Spread=Lift=0; Inspected=0; Tool=-1; Tracking=CursorReady=false;
    Selected=-1;
    Load->Destroy();
    Load.Reset();
    Cell=0;
    Report=false;
    if(auto* PC=Cast<APlayerController>(GetController())) if(auto* HUD=Cast<AClinicHUD>(PC->GetHUD())) HUD->Archive();
}

void AClinicHUD::DrawHUD()
{
    Super::DrawHUD();
    if (Menu()) return;
    auto* P=Cast<AAutopsySimulatorCharacter>(PlayerOwner->GetPawn());
    if (!P || !Canvas) return;

    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/900.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Paper(.85f,.79f,.63f),Ink(.018f,.049f,.047f),Gold(.87f,.56f,.19f),Dark(.006f,.019f,.022f,.94f);
    auto Line=[&](FString T,float L,float Top,FLinearColor Color,float Width=660.f)
    {
        UFont* Font=GEngine->GetMediumFont();
        float W,H;
        GetTextSize(T,W,H,Font,1.f);
        DrawText(T,Color,L,Top,Font,S*FMath::Min(1.55f,Width/FMath::Max(W,1.f)),false);
    };
    const FLinearColor Brass=FLinearColor::FromSRGBColor(FColor(231,189,120));
    const FLinearColor Ivory=FLinearColor::FromSRGBColor(FColor(251,239,209));
    const FLinearColor Sage=FLinearColor::FromSRGBColor(FColor(161,200,188));
    const FLinearColor Night(.003f,.011f,.013f,.96f);
    auto Type=[&](const FString& Str,float L,float T,float Size,FLinearColor C,float Limit=650,bool Centered=false)
    {
        PrintInk(Str,L,T,Size,C,Limit,Centered,S);
    };
    auto Trim=[&](float L,float T,float W,float H,int U,int V,int UW,int VH,float Alpha=1)
    {
        DrawTexture(Folio,L,T,W*S,H*S,U/1024.f,V/1024.f,UW/1024.f,VH/1024.f,FLinearColor(1,1,1,Alpha));
    };
    auto Shade=[&](float Top,float Bottom)
    {
        DrawTexture(Folio,0,0,Canvas->SizeX,S*Top,0,0,1,.5f);
        DrawTexture(Folio,0,Canvas->SizeY-S*Bottom,Canvas->SizeX,S*Bottom,0,.5f,1,-.5f);
    };
    auto Arc=[&](FVector2D C,float Radius,float Start,float Sweep,FLinearColor Color,float Thickness)
    {
        const int Steps=FMath::Max(2,FMath::CeilToInt(FMath::Abs(Sweep)/7));
        for(int I=0;I<Steps;++I)
        {
            auto U=C+FVector2D(0,-Radius*S).GetRotated(Start+Sweep*I/Steps);
            auto V=C+FVector2D(0,-Radius*S).GetRotated(Start+Sweep*(I+1)/Steps);
            DrawLine(U.X,U.Y,V.X,V.Y,Color,Thickness*S);
        }
    };
    auto Cursor=[&](FVector2D C)
    {
        Arc(C,8,0,360,Night,4); Arc(C,8,0,360,Ivory,1.4f);
        DrawRect(Brass,C.X-2*S,C.Y-2*S,4*S,4*S);
    };
    if(P->Examining && P->SheetClear && P->CursorReady && P->WheelOpen())
    {
        DrawRect(FLinearColor(.001f,.006f,.009f,.73f),0,0,Canvas->SizeX,Canvas->SizeY);
        Shade(230,230);
        const int Hot=P->WheelSector();
        const TCHAR* Names[]={TEXT("切开刀"),TEXT("牵开钳"),TEXT("胸廓提具"),TEXT("取样钳"),TEXT("吸引器"),TEXT("针筒")};
        const float Side=640*S;
        DrawTexture(Dial,X-Side*.5f,Y-Side*.5f,Side,Side,0,0,1,1);
        for(int I=0;I<6;++I)
        {
            const bool Ready=P->CanEquip(I);
            if(!Ready && Hot!=I) continue;
            const float Alpha=Ready?(I==Hot?1.f:.38f):.15f;
            DrawTexture(DialOn,X-Side*.5f,Y-Side*.5f,Side,Side,(I%3)/3.f,(I/3)*.5f,1/3.f,.5f,FLinearColor(1,1,1,Alpha));
            Arc({X,Y},266,I*60-28,56,Ready?Brass:Sage,Ready?4:1);
        }
        Type(Hot<0?TEXT("选择器械"):Names[Hot],X,Y-10*S,25,Ivory,154,true);
        Type(Hot<0?TEXT("松开 Q 返回"):P->CanEquip(Hot)?TEXT("左键确认"):TEXT("暂不可用"),X,Y+41*S,16,Brass,148,true);
        Type(TEXT("器 械 盘"),X,Y-349*S,23,Ivory,200,true);
        Type(TEXT("Q   松开取消      /      左键确认"),X,Y+350*S,17,Ivory,440,true);
        Cursor(P->Pointer);
        return;
    }
    auto Ribbon=[&](FString Header,FString Main,FString Detail,float Value)
    {
        const float H=Detail.IsEmpty()?90:124;
        DrawTexture(Ledger,22*S,23*S,540*S,H*S,.5f,1291/1536.f,.5f,244/1536.f);
        Trim(33*S,36*S,62,62,12,777,196,196);
        Type(Header,106*S,48*S,14,Brass,340);
        Type(Main,106*S,81*S,20,Ivory,375);
        if(!Detail.IsEmpty()) Type(Detail,47*S,119*S,16,Sage,420);
        for(int I=0;I<10;++I)
        {
            DrawRect(FLinearColor(.13f,.21f,.20f),24*S+I*44*S,(21+H)*S,40*S,2*S);
            DrawRect(Brass,24*S+I*44*S,(21+H)*S,40*S*FMath::Clamp(Value*10-I,0.f,1.f),2*S);
        }
    };
    auto Tests=[&](int Id,int Mask)
    {
        const auto& R=P->Records[Id];
        const int Total=int(FMath::CountBits64(R.Tests&Mask));
        const int Column=Total>10?2:1;
        const int Rows=(Total+Column-1)/Column;
        const float W=Column==2?1200:766,H=266+46*FMath::Max(Rows,1);
        const float L=X-W*S*.5f,T=Y-H*S*.5f;
        DrawRect(FLinearColor(.002f,.006f,.008f,.68f),0,0,Canvas->SizeX,Canvas->SizeY);
        DrawRect(Night,L,T,W*S,H*S);
        DrawRect(Brass,L,T,W*S,2*S);
        Trim(L+32*S,T+25*S,76,76,12,777,196,196);
        Type(TEXT("检 验 报 告"),L+122*S,T+48*S,29,Ivory);
        Type(TEXT("P A T H O L O G Y     /     R E P O R T"),L+123*S,T+85*S,12,Brass);
        Line(R.Label,L+(W-350)*S,T+47*S,Paper,310);
        int N=0;
        for(int J=0;J<Column;++J)
        {
            const float A=L+(32+J*W/Column)*S;
            Type(TEXT("编号     检材"),A,T+141*S,16,Sage);
            Type(TEXT("检验结果"),A+224*S,T+141*S,16,Sage);
            DrawRect(Brass,A,T+160*S,(W/Column-64)*S,S);
        }
        for(int I=0;I<20;++I)
        {
            const int Bit=1<<I;
            if(!(R.Tests&Mask&Bit)) continue;
            const bool Flag=R.Flags&Bit;
            FString Result=Flag?TEXT("异常"):TEXT("未见异常");
            if(Flag && I<10) Result+=TEXT("  ·  ")+P->FindingFor(Id);
            if(I>=10) Result+=R.Toxic&Bit?TEXT("  ·  毒理阳性"):TEXT("  ·  毒理阴性");
            const float A=L+(32+N/Rows*W/Column)*S,B=T+(184+46*(N%Rows))*S;
            Type(FString::Printf(TEXT("%02d"),I+1),A,B,16,Brass);
            Type(P->SampleName(I),A+60*S,B,18,Ivory,152);
            Type(Result,A+224*S,B,18,(Flag || (R.Toxic&Bit))?Brass:Ivory,W/Column-294);
            DrawRect(FLinearColor(.09f,.14f,.13f),A,B+22*S,(W/Column-64)*S,S);
            ++N;
        }
        if(!N) Type(TEXT("暂无已完成的检测"),X,T+186*S,18,Ivory,400,true);
        Type(P->InLab?TEXT("已自动归档     /     点击返回试管架     F 离开"):TEXT("R   返回"),X,T+(H-48)*S,17,Brass,610,true);
    };
    if (P->InLab)
    {
        if (P->LabStep==P->Results) { Tests(-P->Cell-1,P->Batch); return; }
        const auto& R=P->Records[-P->Cell-1];
        const int Count=int(FMath::CountBits64(P->Batch));
        const bool Pick=P->LabStep==P->Choose;
        const bool Go=P->LabStep==P->Loaded;
        const bool Done=P->LabStep==P->Ready;
        const bool Carry=Pick||Go;
        const bool Liquid=(P->Batch>>10)!=0;
        const FString Station=Liquid?TEXT("离心机"):TEXT("切片机");
        const int Step=Done?4:Go||P->LabStep==P->Running||P->LabStep==P->Pressing?3:Pick&&!Count?1:2;
        const int Available=int(FMath::CountBits64(P->Tissue|(P->Fluid<<10)));
        const float Base=Canvas->SizeY/S;
        const int Rows=(Available+4)/5;
        Shade(380,Pick?305+Rows*63:290);
        const float Right=Canvas->SizeX-52*S;
        Trim(42*S,33*S,74,74,12,777,196,196);
        Type(TEXT("病理检验室"),130*S,55*S,29,Ivory);
        Type(TEXT("P A T H O L O G Y    /    0 1"),131*S,91*S,12,Brass);
        Type(TEXT("F    离开"),Right-88*S,66*S,17,Ivory);
        const TCHAR* Labels[]={TEXT("选择样本"),TEXT("处理"),TEXT("判读"),TEXT("报告")};
        for(int I=0;I<4;++I)
        {
            float L=X+(I-1.5f)*146*S;
            bool ActiveStep=Step==I+1;
            if(I<3) DrawRect(I+1<Step?Brass:FLinearColor(.17f,.22f,.21f),L+20*S,54*S,106*S,1.2f*S);
            Arc({L,54*S},15,0,360,ActiveStep?Brass:Sage,ActiveStep?2:1);
            Type(FString::FromInt(I+1),L,54*S,16,ActiveStep?Brass:Ivory,30,true);
            Type(Labels[I],L,91*S,ActiveStep?19:16,ActiveStep?Brass:Ivory,118,true);
        }
        FString Hint=TEXT("正在处理样本");
        if(Pick) Hint=Count?TEXT("从试管架拖到")+Station:TEXT("选择样本，最多四份");
        if(Pick && P->ReceiptUntil>GetWorld()->GetTimeSeconds()) Hint=P->Receipt;
        if(Go) Hint=TEXT("从")+Station+TEXT("拖到读数仪");
        if(P->LabStep==P->Running) Hint=FString::Printf(TEXT("检测中    %02d s"),FMath::Max(0,FMath::CeilToInt32(P->LabUntil-GetWorld()->GetTimeSeconds())));
        if(Done) Hint=(R.Flags|R.Toxic)&P->Batch?TEXT("发现异常    ·    点击查看报告"):TEXT("检测完成    ·    点击查看报告");
        const float F=(Base-49-(Pick?Rows*58:0))*S;
        DrawRect(FLinearColor(.52f,.37f,.18f,.68f),48*S,F-32*S,Canvas->SizeX-96*S,1*S);
        Type(Pick?TEXT("检材清单"):TEXT("当前批次"),50*S,F,21,Ivory);
        Type(FString::Printf(TEXT("%02d  /  04"),Count),164*S,F,16,Brass);
        Type(Hint,X+S,F+S,20,Night,525,true);
        Type(Hint,X,F,20,Ivory,525,true);
        Type(Pick?TEXT("左键选择或取消"):TEXT("结果自动归档"),Right-146*S,F,17,Ivory);
        if(Pick)
        {
            for(int I=0;I<20;++I)
            {
                if(!((P->Tissue|(P->Fluid<<10))&(1<<I))) continue;
                const auto C=P->LabCard(I),D=(P->Pointer-C)/S;
                const bool Chosen=(P->Batch&(1<<I))!=0,Finished=(R.Tests&(1<<I))!=0;
                const bool Hover=!Finished && D.X>=0 && D.X<216 && D.Y>=0 && D.Y<54;
                Trim(C.X,C.Y,216,54,0,Chosen?640:520,400,120,Finished?.57f:1.f);
                Trim(C.X+14*S,C.Y+9*S,17,35,I<10?290:410,806,60,126);
                Type(FString::Printf(TEXT("%02d"),I+1),C.X+39*S,C.Y+26*S,14,Chosen?Night:Brass);
                Type(P->SampleName(I)+(Finished?TEXT(" 已检"):TEXT("")),C.X+68*S,C.Y+26*S,17,Chosen?Night:Finished?Sage:Ivory,121);
                if(Hover) DrawRect(Ivory,C.X+7*S,C.Y+49*S,187*S,2*S);
            }
        }
        if(Carry && Count)
        {
            const auto A=P->LabFrom,B=P->LabTo;
            const float Phase=FMath::Frac(float(GetWorld()->GetTimeSeconds()*.42));
            const auto Dir=(B-A).GetSafeNormal();
            const double Length=(B-A).Size();
            for(double D=48*S;D<Length-58*S;D+=14*S)
            {
                auto Dot=A+Dir*D;
                DrawRect(Night,Dot.X-2*S,Dot.Y-2*S,5*S,5*S);
                DrawRect(Brass,Dot.X-S,Dot.Y-S,3*S,3*S);
            }
            for(int I=0;I<2;++I)
            {
                auto C=I?B:A;
                const float Rad=I?46:36;
                const auto Col=I?Brass:Ivory;
                Arc(C,Rad,0,360,Night,4); Arc(C,Rad,0,360,Col,1.7f);
                for(int J=0;J<4;++J) Arc(C,Rad+6,90*J-14+Phase*90,28,Col,3);
                float T=C.Y-(Rad+40)*S;
                Trim(C.X-58*S,T-19*S,116,38,0,I?640:520,400,120);
                Type(I?(Go?FString(TEXT("读数仪")):Station):(Go?Station:FString(TEXT("试管架"))),C.X-2*S,T,17,I?Night:Ivory,94,true);
            }
            if(P->LabDemo && !P->LabDrag)
            {
                const auto C=FMath::Lerp(A,B,double(FMath::SmoothStep(.1f,.9f,Phase)));
                Trim(C.X-11*S,C.Y-22*S,22,44,Liquid?410:290,806,60,126,.84f);
            }
            if(P->LabDrag)
            {
                Trim(P->Pointer.X-11*S,P->Pointer.Y-22*S,22,44,Liquid?410:290,806,60,126);
                const float L=FMath::Clamp(float(P->Pointer.X+26*S),8*S,Canvas->SizeX-212*S);
                const float H=FMath::Clamp(float(P->Pointer.Y+22*S),8*S,Canvas->SizeY-(24+Count*31)*S);
                DrawRect(Night,L,H,200*S,(18+31*Count)*S);
                DrawRect(Brass,L,H,2*S,(18+31*Count)*S);
                int Row=0;
                for(int I=0;I<20;++I) if(P->Batch&(1<<I))
                    Type(P->SampleName(I),L+16*S,H+(24+31*Row++)*S,17,Ivory,168);
            }
        }
        if(Done)
        {
            Trim(X-190*S,Y-37*S,380,74,0,640,400,120);
            Type(TEXT("点击查看报告"),X,Y,23,Night,300,true);
        }
        Cursor(P->Pointer);
        return;
    }
    if (P->ShowTests && (P->Roster || (P->Report && P->Cell<0)))
    {
        Tests(P->Roster?P->FileIndex:-P->Cell-1,~0);
        return;
    }
    if (!P->Examining && !P->Report && !P->Roster && P->NearLab())
    {
        Trim(X-98*S,Y+40*S,196,44,0,640,400,120);
        Type(TEXT("F   样本检测台"),X-4*S,Y+62*S,18,Ink,162,true);
    }
    if (P->Examining && P->Load.IsValid())
    {
        const int Recorded=int(FMath::CountBits64(P->Inspected));
        FString Meta=FString::Printf(TEXT("C-%02d    /    已记录  %02d  ·  10"),-P->Cell,Recorded);
        FString Detail=TEXT("F  返回      Tab  复核");
        float Value=P->Pull;
        if(P->SheetClear)
        {
            Value=P->Progress();
            if(P->Wet())
            {
                Value=P->Collected();
                Detail=FString::Printf(TEXT("吸引瓶    已收集  %d%%      F  返回"),FMath::FloorToInt(Value*100));
            }
            else if(P->Lifted)
            {
                Value=P->Tool==5 && P->Tracking?P->DrawTime:Recorded*.1f;
                Detail=P->SampleStatus();
                Meta+=TEXT("     F 返回   Tab 复核");
            }
        }
        Ribbon(Meta,P->ReceiptUntil>GetWorld()->GetTimeSeconds()?P->Receipt:P->ExamPrompt(),Detail,Value);
        if (!P->SheetClear) return;
        if (!P->CursorReady) return;
        if (!P->AutoLift && !P->Lifted && P->Tool==P->Phase())
        {
            const float V=P->Progress();
            const auto A=P->Guide(0),End=P->Guide(P->Phase()==2?.18f:1.f),Axis=End-A,B=P->Guide(V);
            if (P->Phase()==0)
            {
                const double Dash=14*S/FMath::Max(1.,Axis.Size());
                if (Dash>0) for (double T=V;T<1;T+=Dash)
                {
                    const auto From=A+Axis*T,To=A+Axis*FMath::Min(1.,T+Dash*.55);
                    DrawLine(From.X,From.Y,To.X,To.Y,Gold,2*S);
                }
                
            }
            else
            {
                const auto Dir=Axis.GetSafeNormal();
                const FVector2D Side(-Dir.Y,Dir.X);
                DrawLine(B.X,B.Y,End.X,End.Y,Gold,3*S);
                for (int Sign : {-1,1})
                {
                    const auto Tip=End-Dir*14*S+Side*Sign*8*S;
                    DrawLine(End.X,End.Y,Tip.X,Tip.Y,Gold,3*S);
                }
            }
        }
        if (P->Wet() && !P->WheelOpen())
        {
            const float V=P->Collected();
            if (P->Tool==4 && P->Tank.IsValid())
            {
                for (int I=0;I<3;++I)
                {
                    if (P->Pools[I]<=0) continue;
                    const auto Center=Project(P->Load->GetActorTransform().TransformPosition(FVector(0,-40+I*12,20.42-.91*V)));
                    const float R=FMath::Max(9.f,19.f*FMath::Sqrt(P->Pools[I]))*S;
                    for (int J=0;J<16;++J)
                    {
                        const double A=J*UE_DOUBLE_PI/8, B=A+.31;
                        DrawLine(Center.X+R*FMath::Cos(A),Center.Y+R*FMath::Sin(A),
                            Center.X+R*FMath::Cos(B),Center.Y+R*FMath::Sin(B),FLinearColor(.98f,.8f,.51f,.6f),1.4*S);
                    }
                }
                const auto Port=Project(P->Tank->GetComponentLocation()+FVector(0,0,5));
                const FVector2D Tip=P->Pointer;
                const auto Grip=Project(P->Hands[1]->GetComponentLocation());
                const FVector2D Handle(Grip.X,Grip.Y);
                const FVector2D End(Port.X,Port.Y);
                auto Prev=Handle;
                for (int I=1;I<=18;++I)
                {
                    const double T=I/18.;
                    const auto Next=Handle+(End-Handle)*T+FVector2D(0,360*S*T*(1-T));
                    DrawLine(Prev.X,Prev.Y,Next.X,Next.Y,Ink,7*S);
                    DrawLine(Prev.X,Prev.Y-2*S,Next.X,Next.Y-2*S,Paper,1*S);
                    Prev=Next;
                }
                DrawRect(P->PoolAtPointer()>=0?Gold:Ink,Tip.X-3*S,Tip.Y-3*S,6*S,6*S);
                return;
            }
        }
        if (P->Lifted && !P->WheelOpen())
        {
            if (P->Tool==0 && P->Tracking)
                DrawLine(P->StrokeStart.X,P->StrokeStart.Y,P->StrokeEnd.X,P->StrokeEnd.Y,FLinearColor(.32f,.025f,.018f),4*S);
            if (P->Selected>=0 && P->Slide==1 && (P->Sectioned & (1<<P->Selected)) && !(P->Tissue & (1<<P->Selected)))
            {
                const auto Site=P->SampleSite();


                if (P->Tool==3) DrawRect(Gold,Site.X-3*S,Site.Y-3*S,6*S,6*S);
            }
        }
        Cursor(P->Pointer);
        return;
    }
    int32 Done=0,Right=0;
    for (auto& R:P->Records) if (R.Filed){++Done; Right+=P->Books.Slots[&R-P->Records].Serial&&R.Answer==R.Options[R.Choice];}
    if (!P->Roster && !P->Report)
    {
        DrawRect(Paper,X-S,Y-S,2*S,2*S);
        FString T;
        if (P->ReceiptUntil>GetWorld()->GetTimeSeconds()) T=P->Receipt;
        else if (P->Cell) T=P->Records[FMath::Abs(P->Cell)-1].Label;
        else if (Done==8) T=FString::Printf(TEXT("柜位已空   相符 %d   请用电脑接单"),Right);
        else if (P->VanCase.IsValid()) T=FString::Printf(TEXT("准备室外待接收  1    ·    冷藏在库  %d"),7-Done);
        else T=FString::Printf(TEXT("冷藏区   %d / 8 在库     G 查看档案"),8-Done);
        if (!P->Pushing && P->GetActorLocation().X>510)
        {
            FVector Eye;
            FRotator Aim;
            PlayerOwner->GetPlayerViewPoint(Eye,Aim);
            FHitResult Hit;
            if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Aim.Vector()*325.,ECC_Visibility,FCollisionQueryParams(NAME_None,false,P)) && Hit.GetActor())
                for (int32 i=0;i<8;++i)
                {
                    if (!Hit.GetActor()->ActorHasTag(FName(*FString::Printf(TEXT("Cell%d"),i+1)))) continue;
                    const auto& R=P->Records[i];
                    DrawRect(Dark,X-266*S,Y+32*S,532*S,44*S);
                    Type(!P->Books.Slots[i].Serial?FString::Printf(TEXT("C-%02d    空柜"),i+1):R.Label+((i+1==P->Books.Pending && P->VanCase.IsValid())?TEXT("    车内待接收"):R.Filed?TEXT("    已归档"):FMath::Abs(P->Cell)==i+1?TEXT("    已取出"):P->Cell?TEXT("    在库"):TEXT("    E 装车")),X-250*S,Y+54*S,18,Ivory,500);
                    break;
                }
        }
        const FString ActionHint=AtComputer()?TEXT("E  使用值班电脑"):P->TransferTime>=0?TEXT("正在移至推床…"):P->Pushing?TEXT("E  停放推床"):P->Cell>0?TEXT("送往解剖室    E  移交"):P->Cell<0?(P->NearLab()?TEXT("F 样本检测台"):P->SheetClear?TEXT("F 解剖检查    Tab 复核登记"):TEXT("台旁 F 俯视揭布    Tab 复核登记")):P->VanCase.IsValid()?(P->VanOpen?TEXT("停好推床后对准车内担架按 E"):TEXT("E  操作卷帘门按钮或车尾双门")):TEXT("G  柜位记录");
        Ribbon(FString::Printf(TEXT("第 %d 夜   %s   /   经费 %d 元"),P->Books.Day,*P->Books.Time(),P->Books.Funds),T,P->Hints?ActionHint:FString(),Done/8.f);
        if(Done>0 && !P->Cell && P->ReceiptUntil>GetWorld()->GetTimeSeconds() && P->Receipt.StartsWith(TEXT("判断")))
            DrawTexture(Ledger,470*S,24*S,111*S,81*S,0,1290/1536.f,300/2048.f,220/1536.f);
        return;
    }
    const float L=X-548*S,B=Y-344*S;
    const FLinearColor Sepia(.26f,.18f,.095f),Vermilion(.37f,.035f,.019f),Rule(.32f,.24f,.13f,.49f);
    DrawRect(FLinearColor(.002f,.008f,.01f,.7f),0,0,Canvas->SizeX,Canvas->SizeY);
    DrawRect(Night,L-9*S,B-9*S,1114*S,706*S);
    DrawTexture(Ledger,L,B,1096*S,688*S,0,0,1,1280/1536.f);
    auto Text=[&](FString V,float U,float Z,float E,FLinearColor C,float Cap=960)
    {Type(V,L+U*S,B+Z*S,E,C,Cap);};
    auto Bar=[&](float U,float Z,float W,float H,FLinearColor C)
    {DrawRect(C,L+U*S,B+Z*S,W*S,H*S);};
    auto Seal=[&](int I,float U,float Z)
    {DrawTexture(Ledger,L+U*S,B+Z*S,132*S,96*S,I*320/2048.f,1290/1536.f,300/2048.f,220/1536.f);};
    Bar(26,26,1044,100,Ink);
    Trim(L+43*S,B+36*S,80,80,12,777,196,196);
    Text(P->Roster?TEXT("柜 位 记 录"):TEXT("案 件 复 核"),142,62,31,Ivory);
    Text(P->Roster?TEXT("C O L D    S T O R A G E    /    0 1"):TEXT("C A S E    R E V I E W    /    0 2"),144,100,12,Brass);
    Bar(49,606,998,1.5f,Sepia);
    if(P->Roster)
    {
        Text(FString::Printf(TEXT("空柜   %02d / 08      ·      判断相符   %02d"),Done,Right),705,74,18,Brass,320);
        const TCHAR* Heads[]={TEXT("柜号"),TEXT("案件编号"),TEXT("姓名"),TEXT("性别"),TEXT("年龄"),TEXT("状态"),TEXT("已检"),TEXT("复核结论")};
        const int Col[]={65,157,320,459,546,635,781,864};
        for(int I=0;I<8;++I) Text(Heads[I],Col[I],160,16,Sepia);
        Bar(49,183,998,2,Sepia);
        for(int I=0;I<8;++I)
        {
            const auto& R=P->Records[I];
            const bool Focus=I==P->FileIndex,Match=R.Options[R.Choice]==R.Answer;
            const float Z=211+51*I;
            if(Focus){Bar(46,Z-24,1004,48,Ink);Bar(46,Z-24,5,48,Brass);}
            else Bar(49,Z+25,998,1,Rule);
            const auto Color=Focus?Ivory:Ink;
            const auto Accent=Focus?Brass:Vermilion;
            TArray<FString> Parts;
            R.Label.ParseIntoArrayWS(Parts);
            Text(FString::Printf(TEXT("C-%02d"),I+1),Col[0],Z,17,Focus?Brass:Sepia);
            if(!P->Books.Slots[I].Serial){Text(TEXT("空柜"),Col[5],Z,18,Color);continue;}
            Text(FString::Printf(TEXT("#%06d"),R.Serial),Col[1],Z,17,Color);
            Text(Parts.IsValidIndex(2)?Parts[2]:FString(),Col[2],Z,20,Color,123);
            Text(R.Female?TEXT("女"):TEXT("男"),Col[3],Z,18,Color);
            Text(FString::FromInt(R.Age),Col[4],Z,18,Color);
            const bool Waiting=I+1==P->Books.Pending && P->VanCase.IsValid();
            const FString State=R.Filed?TEXT("已归档"):Waiting?TEXT("车内待接收"):P->Cell==I+1?TEXT("转运中"):P->Cell==-I-1?TEXT("待复核"):TEXT("在库");
            Text(State,Col[5],Z,18,Waiting||FMath::Abs(P->Cell)==I+1?Accent:Color,133);
            Text(FString::FromInt(int(FMath::CountBits64(R.Tests))),Col[6],Z,18,Color);
            Text(R.Filed?FString(Match?TEXT("相符  "):TEXT("有误  "))+Catalog[R.Answer].Cause:TEXT("—"),Col[7],Z,17,R.Filed&&!Match?Accent:Color,169);
        }
        Text(TEXT("↑ ↓   选择案件          R   化验记录          G   返回"),58,642,17,Ink);
        Text(TEXT("I N D E X    /    0 8"),880,642,13,Sepia);
    }
    else if(P->Cell<0)
    {
        const auto& R=P->Records[-P->Cell-1];
        const bool Ready=P->ReadyToFile();
        const bool Busy=P->LabStep==P->Running||P->LabStep==P->Pressing;
        Text(R.Label,560,74,20,Ivory,470);
        Text(TEXT("复核意见"),60,170,22,Vermilion);
        Text(Ready?P->Books.Slots[-P->Cell-1].Description()+TEXT("     ")+P->Books.Slots[-P->Cell-1].Goal():FString::Printf(TEXT("检查尚未完成    已记录 %d / 10"),int(FMath::CountBits64(P->Inspected))),60,222,21,Ink,966);
        Bar(52,258,989,1.4f,Sepia);
        Text(TEXT("死因判定"),60,298,21,Sepia);
        Bar(682,289,1,273,Rule);
        for(int I=0;I<3;++I)
        {
            const float Z=359+74*I;
            const bool Chosen=I==R.Choice;
            if(Chosen)Bar(57,Z-30,583,60,Ink);
            else Bar(57,Z+30,583,1,Rule);
            const FLinearColor C=Chosen?Brass:Sepia;
            Arc({L+88*S,B+Z*S},10,0,360,C,1.5f);
            if(Chosen)
            {
                DrawLine(L+82*S,B+Z*S,L+87*S,B+(Z+5)*S,C,2*S);
                DrawLine(L+87*S,B+(Z+5)*S,L+98*S,B+(Z-9)*S,C,2*S);
            }
            Text(Catalog[R.Options[I]].Cause,122,Z,22,Chosen?Ivory:Ink,488);
        }
        Text(TEXT("检材统计"),725,298,21,Sepia);
        const TCHAR* Names[]={TEXT("组织"),TEXT("体液"),TEXT("已检测")};
        const int Counts[]={P->Tissue,P->Fluid,R.Tests};
        for(int I=0;I<3;++I)
        {
            Text(Names[I],728,350+44*I,18,Ink);
            Text(FString::Printf(TEXT("%02d 份"),int(FMath::CountBits64(Counts[I]))),945,350+44*I,18,Ink);
            Bar(725,371+44*I,291,1,Rule);
        }
        Seal(Ready&&!Busy?1:2,868,474);
        Text(Busy?TEXT("化验进行中，结果写入后可归档"):Ready?TEXT("Enter   确认归档"):TEXT("完成全部器官记录后可归档"),58,642,18,Vermilion,440);
        Text(TEXT("↑ ↓   选择     R   详情     Tab   返回"),653,642,17,Ink,370);
    }
}

void AClinicHUD::PrintInk(const FString& Str,float L,float T,float Size,FLinearColor C,float Limit,bool Centered,float S)
{
        #include "ClinicGlyphs.inl"
        auto Advance=[](TCHAR Ch){return Ch<128?(Ch==' '?.38f:Ch=='I'||Ch=='i'||Ch==':'||Ch=='.'?.42f:Ch=='W'||Ch=='M'?1.f:.72f):1.04f;};
        float Width=0;
        for(auto Ch:Str) Width+=Advance(Ch);
        const float Em=S*FMath::Min(Size,Limit/FMath::Max(.01f,Width));
        if(Centered) L-=Width*Em*.5f;
        if(!ScriptFace || !ScriptFace->GetResource())
        {
            DrawText(Str,C,L,T-10*S,GEngine->GetMediumFont(),Em/13.f);
            return;
        }
        for(auto Ch:Str)
        {
            int I;
            float D=Advance(Ch)*Em;
            if(Ch!=' ' && Glyphs.FindChar(Ch,I))
                DrawTexture(ScriptFace,FMath::RoundToFloat(L+D*.5f-Em*.7f),FMath::RoundToFloat(T-Em*.7f),Em*1.4f,Em*1.4f,(I%32)/32.f,(I/32)/32.f,1/32.f,1/32.f,C);
            else if(Ch!=' ') DrawText(FString::Chr(Ch),C,L,T-.56f*Em,GEngine->GetMediumFont(),Em/13.f);
            L+=D;
        }
}

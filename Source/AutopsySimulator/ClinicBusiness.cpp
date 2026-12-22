#include "ClinicBusiness.h"
namespace {
int Bits(int M){return int(FMath::CountBits64(M));}
}
FString FNightOrder::Description() const
{
    const TCHAR* Names[]={TEXT("既有案件"),TEXT("普通委托"),TEXT("私人委托"),TEXT("疑难案件"),TEXT("高额委托"),TEXT("重新鉴定")};
    return FString::Printf(TEXT("#%06d    %s    %d 元"),Serial,Names[Kind+1],Fee);
}
FString FNightOrder::Goal() const
{
    const TCHAR* Goals[]={TEXT("相符 180 元，修正 70 元"),TEXT("三个不同器官取样"),TEXT("三处组织取样"),TEXT("两处组织及另一器官液检"),TEXT("四个器官取样，含两处液检"),TEXT("胃液毒检及三处组织取样")};
    return Goals[Kind+1];
}
FString FNightBooks::Rank() const
{
    const TCHAR* Titles[]={TEXT("濒临倒闭"),TEXT("重新营业"),TEXT("小有名气"),TEXT("值得信赖"),TEXT("知名鉴定所")};
    return FString::Printf(TEXT("%d 星  %s  声望 %d"),Stars(),Titles[Stars()-1],Reputation);
}
void FNightBooks::Init(int First)
{
    if(Next)return;
    Slots.SetNum(8);Offers.SetNum(3);Draft.Init(0,27);
    for(int I=0;I<8;++I)Slots[I].Serial=First+I;
    Next=First+8;
    for(int I=0;I<3;++I)Roll(I);
}
void FNightBooks::Roll(int Index)
{
    static const int W[][5]={{100},{100},{68,32},{54,27,19},{38,20,17,15,10}};
    static const int Low[]={200,350,600,800,1000},High[]={350,600,900,1500,2000};
    if(Next>999999)Next=100000;
    FRandomStream R(Next);
    int N=R.RandRange(0,99),K=0;
    while(K<4 && N>=W[Stars()-1][K]){N-=W[Stars()-1][K];++K;}
    auto& O=Offers[Index]; O.Kind=K;O.Serial=Next++;O.Fee=R.RandRange(Low[K],High[K]);O.Prior=K==4?R.RandRange(0,15):-1;
}
void FNightBooks::Post(FString Item,int Amount,int Elapsed)
{
    Funds+=Amount; Minutes+=Elapsed;
    Journal.Add(FString::Printf(TEXT("%s    %s    %+d 元    余额 %d"),*Time(),*Item,Amount,Funds));
}
FString FNightBooks::Buy(int I)
{
    const int Prices[]={60,90,420,280};
    const TCHAR* Goods[]={TEXT("标本试管"),TEXT("检测试剂"),TEXT("快速检测模块"),TEXT("吸引器升级")};
    if((I==2&&Fast)||(I==3&&Pump))return TEXT("已安装");
    if(Funds<Prices[I])return TEXT("经费不足");
    if(I==0)Tubes+=12;
    if(I==1)Reagents+=10;
    if(I==2)Fast=true;
    if(I==3)Pump=true;
    Post(Goods[I],-Prices[I]);return TEXT("采购完成");
}
FString FNightBooks::Test(int Batch,int Serial)
{
    const int Liquid=Bits(Batch>>10),Slides=Bits(Batch&1023);
    if(Liquid>Reagents)return TEXT("试剂不足，请采购或只做组织切片");
    if(Funds<Liquid*20)return TEXT("液检经费不足，可改做组织切片");
    Reagents-=Liquid;
    const int Fee=20*Liquid+25*FMath::Min(Slides,(Funds-20*Liquid)/25);
    LabCost+=Fee;
    Post(FString::Printf(TEXT("#%06d 液检 %d 制片 %d"),Serial,Liquid,Slides),-Fee,Liquid*(Fast?5:10)+Slides*10);
    return {};
}
int FNightBooks::Settle(int Slot,int Tissue,int Fluid,int Tested,bool Match)
{
    const auto& O=Slots[Slot];
    const int Liquid=Tested>>10, Samples=Bits(Tissue|Fluid);
    const bool Evidence[]={false,Samples>=3,Bits(Tissue)>=3,Bits(Tissue)>=2&&(Liquid&~Tissue),Samples>=4&&Bits(Liquid)>=2,(Liquid&16)&&Bits(Tissue)>=3};
    const int Duration[]={50,50,60,90,100,90};
    const int Base=O.Kind<0?70:O.Fee*30/100, Judgment=Match?(O.Kind<0?110:O.Fee/2):0;
    const int Bonus=Match&&Evidence[O.Kind+1]?O.Fee-Base-Judgment:0;
    const int Pay=Base+Judgment+Bonus,Change=Match?1:Reputation>0?-1:0;
    Reputation+=Change;Delta+=Change;Income+=Pay;++Completed;Correct+=Match;
    Post(FString::Printf(TEXT("#%06d 基础 %d 判断 %d 证据 %d 声望 %+d"),O.Serial,Base,Judgment,Bonus,Change),Pay,Duration[O.Kind+1]-(Pump?5:0));
    Draft.Init(0,27);
    return Pay;
}
void FNightBooks::Close()
{
    const int Fees=370+Overtime();
    History.Add(FString::Printf(TEXT("第 %d 日   %s   完成 %d   相符 %d   声望 %+d   收入 %d   支出 %d   余额 %d"),Day,*Time(),Completed,Correct,Delta,Income,Opening+Income-Funds+Fees,Funds-Fees));
    History.Append(Journal);History.Add(FString::Printf(TEXT("租金 150   水电 80   冷藏 60   废物 50   维护 30   加班 %d"),Overtime()));
    Funds-=Fees;Opening=Funds;++Day;
    Journal.Reset();Income=LabCost=Minutes=Completed=Correct=Delta=0;
    for(int I=0;I<3;++I)Roll(I);
}

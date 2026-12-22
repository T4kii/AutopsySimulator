#pragma once
namespace NightAdvisor {
constexpr int Evidence[16][10]={{4,6,1,1,1,1,1,1,1,1},
{7,4,1,1,1,1,1,1,1,1},
{1,1,1,2,1,1,1,1,2,1},
{1,1,1,1,1,1,1,1,1,1},
{1,1,1,1,3,1,1,1,3,1},
{1,1,1,1,4,1,1,3,4,1},
{1,1,2,1,5,1,1,1,1,1},
{1,1,3,1,1,1,1,4,1,1},
{1,7,1,1,1,3,3,1,1,1},
{1,1,1,1,6,1,1,1,5,1},
{1,1,1,1,1,1,1,1,6,2},
{1,1,1,1,1,1,1,1,7,3},
{2,7,1,1,1,1,1,1,1,1},
{1,2,1,1,6,1,1,1,1,1},
{1,1,1,1,1,1,2,4,1,1},
{1,1,1,1,1,1,1,2,2,1}};
const TCHAR* Causes[]={TEXT("心源性猝死"),TEXT("急性肺部事件"),TEXT("急性胰腺炎并发症"),TEXT("中毒"),TEXT("胃溃疡大出血"),TEXT("胃穿孔并发腹膜炎"),TEXT("急性肝衰竭"),TEXT("肝硬化并发症"),TEXT("严重肾衰竭"),TEXT("小肠梗阻"),TEXT("肠道缺血坏死"),TEXT("重症结肠炎"),TEXT("重症心肌炎"),TEXT("胃内容物误吸窒息"),TEXT("肾盂肾炎并发脓毒症"),TEXT("脾破裂大出血")};
const TCHAR* Fields[]={TEXT("心脏"),TEXT("肺部"),TEXT("肝脏"),TEXT("胰腺"),TEXT("胃"),TEXT("左肾"),TEXT("右肾"),TEXT("脾脏"),TEXT("小肠"),TEXT("结肠"),TEXT("胃内毒检"),TEXT("心脏液检"),TEXT("肺部液检"),TEXT("肝脏液检"),TEXT("胰腺液检"),TEXT("胃液检"),TEXT("左肾液检"),TEXT("右肾液检"),TEXT("脾脏液检"),TEXT("小肠液检"),TEXT("结肠液检"),TEXT("肝组织毒检"),TEXT("左肾组织毒检"),TEXT("右肾组织毒检"),TEXT("肝脂肪变"),TEXT("小肠内容物"),TEXT("胃内外观")};
const TArray<FString> Choices[]={
{TEXT("未录入"),TEXT("未见异常"),TEXT("心肌坏死区密集炎细胞浸润"),TEXT("心肌局灶陈旧纤维化"),TEXT("心肌多灶性损害"),TEXT("心肌肥厚，纤维排列异常"),TEXT("心肌大范围缺血性损害"),TEXT("右心腔扩张")},
{TEXT("未录入"),TEXT("未见异常"),TEXT("食物残渣广泛阻塞气道"),TEXT("肺尖陈旧瘢痕"),TEXT("肺组织大范围实变"),TEXT("肺动脉内见阻塞性栓子"),TEXT("肺组织淤血"),TEXT("肺组织水肿，切面渗液")},
{TEXT("未录入"),TEXT("肝小叶结构完整"),TEXT("大片肝细胞崩解，结构疏松"),TEXT("粗大结节间见纤维隔")},
{TEXT("未录入"),TEXT("未见异常"),TEXT("广泛出血及坏死，周围组织受累")},
{TEXT("未录入"),TEXT("胃壁未见明显异常"),TEXT("轻度慢性胃炎"),TEXT("胃壁凹陷深及黏膜下，附血凝块"),TEXT("胃壁全层破口，边缘渗液"),TEXT("胃黏膜见散在出血点"),TEXT("胃腔扩张，胃壁连续")},
{TEXT("未录入"),TEXT("肾组织结构完整"),TEXT("左肾小型单纯囊肿"),TEXT("皮髓质分界模糊，肾小管广泛受损")},
{TEXT("未录入"),TEXT("肾组织结构完整"),TEXT("肾盂及肾实质多发化脓灶"),TEXT("皮髓质分界模糊，肾小管广泛受损")},
{TEXT("未录入"),TEXT("包膜完整，未见破裂"),TEXT("脾包膜破裂伴大片出血"),TEXT("脾表面附浑浊絮状物"),TEXT("脾脏增大，切面淤血")},
{TEXT("未录入"),TEXT("小肠壁未见明显异常"),TEXT("肠管外侧见斑状出血"),TEXT("肠腔内见暗色血性物"),TEXT("肠管外侧附浑浊絮状物"),TEXT("肠管由扩张骤转塌陷"),TEXT("肠壁节段发黑，邻近血管阻塞"),TEXT("小肠黏膜轻度水肿")},
{TEXT("未录入"),TEXT("肠壁完整，未见明显异常"),TEXT("邻近小肠的结肠壁斑片苍白"),TEXT("结肠黏膜大片溃损伴浑浊渗出")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("阴性"),TEXT("有毒物质"),TEXT("毒蘑菇"),TEXT("有毒植物"),TEXT("霉菌毒素"),TEXT("杀虫剂"),TEXT("灭鼠剂"),TEXT("工业溶剂"),TEXT("重金属"),TEXT("有毒清洁剂")},
{TEXT("未录入"),TEXT("伴脂肪变")},
{TEXT("未录入"),TEXT("可见浅色颗粒"),TEXT("深色液体和碎屑"),TEXT("可见纤维碎片")},
{TEXT("未录入"),TEXT("少量稀薄液体"),TEXT("浅色颗粒和食物残渣"),TEXT("深色液体和碎屑"),TEXT("混有植物纤维的食糜")},
};
TArray<FString> Analyze(const TArray<int32>& D)
{
    TArray<TPair<int,int>> Scores;
    bool Conflict=false;
    auto Add=[&](int Id,int Main,bool Support,bool Against){
        if(!Main)return;
        Conflict|=Against;
        Scores.Emplace(Id,56+12*(Main>1)+18*Support-18*Against);
    };
    Add(12,(D[0]==2),(D[1]==7),0);
    Add(13,(D[1]==2),(D[4]==6),0);
    Add(14,(D[6]==2),(D[7]==4),0);
    Add(15,(D[7]==2),(D[8]==2),0);
    Add(0,(D[0]==4)+(D[0]==5)+(D[0]==6),(D[1]==6),(D[1]==4)||(D[1]==5));
    Add(1,(D[1]==4)+(D[1]==5),(D[0]==7),(D[0]==4)||(D[0]==5)||(D[0]==6));
    Add(2,(D[3]==2),(D[8]==2),(D[4]==4)||(D[8]==4));
    Add(4,(D[4]==3),(D[8]==3),(D[8]==4)||(D[7]==3));
    Add(5,(D[4]==4),(D[8]==4)||(D[7]==3),(D[8]==3)||(D[8]==2)||(D[3]==2));
    Add(6,(D[2]==2),(D[4]==5),(D[7]==4));
    Add(7,(D[2]==3),(D[7]==4),(D[4]==5));
    Add(8,(D[5]==3)+(D[6]==3),(D[1]==7),(D[1]==4)||(D[1]==5));
    Add(9,(D[8]==5),(D[4]==6),(D[9]==2)||(D[9]==3));
    Add(10,(D[8]==6),(D[9]==2),(D[4]==6)||(D[9]==3));
    Add(11,(D[9]==3),(D[8]==7),(D[8]==6)||(D[8]==5));
    int Best=0,Compounds=0;
    int Sites[14]={4,0,1,2,3,4,5,6,7,8,9,2,5,6};
    int Seen[10]={};
    bool Negative=false;
    for(int I=0;I<14;++I){
        int V=D[I+10],Site=Sites[I];
        if(!V)continue;
        Negative|=V==1;
        if(Seen[Site]&&Seen[Site]!=V)Conflict=true;
        Seen[Site]=V;
    }
    bool Gastric=false;
    for(int I=2;I<Choices[10].Num();++I){
        int Mask=0;
        for(int J=0;J<14;++J)if(D[10+J]==I)Mask|=1<<(Sites[J]==6?5:Sites[J]);
        if(Mask)++Compounds;
        Gastric|=(Mask&16)!=0;
        const int Count=int(FMath::CountBits64(Mask&~16));
        if(Count)Best=FMath::Max(Best,56+18*((Mask&16)!=0)+18*(Count>1)+6*(Count>2));
    }
    Conflict|=Compounds>1||(Best&&Negative);
    if(Best)Scores.Emplace(3,Conflict?FMath::Min(Best-18,52):Best);
    Conflict|=Scores.Num()>1;
    Scores.Sort([](const auto& A,const auto& B){return A.Value==B.Value?A.Key<B.Key:A.Value>B.Value;});
    TArray<FString> Lines;
    Lines.Add(Conflict?TEXT("证据存在冲突，请核对录入"):Scores.IsEmpty()?TEXT("证据不足，请补充主要发现"):TEXT("候选死因"));
    for(auto P:Scores)Lines.Add(FString::Printf(TEXT("%s   %d 分"),Causes[P.Key],P.Value-18*(Scores.Num()>1)));
    if(Gastric&&!Best)Lines.Add(TEXT("请补充胃外毒检"));
    if(Conflict)Lines.Add(TEXT("核对不同样本和部位的记录"));
    return Lines;
}
}

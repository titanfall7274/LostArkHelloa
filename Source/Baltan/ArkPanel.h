#pragma once
#include "SkillCode.h"
#include "WarlordSkills.h"
#include "BookGemList.h"
#include "HAL/PlatformApplicationMisc.h"

struct FArkPanel {
    enum View {Skills,Runes,Gems,Stones,Passives};
    Forge::Setup draft,review;
    int reviewTab=0;
    bool importing=false;
    static constexpr int rows=9, total=Forge::Warlord::normalCount+2;
    static Forge::Warlord::Id rowId(int row){
        using Id=Forge::Warlord::Id;
        return row<Forge::Warlord::normalCount?Id(row):row==total-2?Id::Guardian:Id::JudgmentSpear;
    }
    int first=0,drag=-1;
    bool held=false,dragging=false,scrolling=false;
    double startX=0,startY=0,thumbOffset=0;
    FString gemQuery;
    void query(const FString& value){
        gemQuery=value.Left(24);gemFilter=-1;gemSelection=gemPage=0;
    }
    void focusSkill(int id){
        skill=id;
        int row=id<int(Forge::Warlord::Id::Guardian)?id:id==int(Forge::Warlord::Id::Guardian)?total-2:total-1;
        first=std::clamp(first,std::max(0,row-rows+1),std::min(total-rows,row));
    }
    void startDrag(int id){
        drag=id;dragging=false;startX=mx;startY=my;
    }
    void cancelDrag(){drag=-1;dragging=scrolling=false;}
    int targetKey()const{
        for(int k=0;k<9;k++)if(hover(23+k*40.6,249,40.6,42))return k;
        return -1;
    }
    void pointer(bool down,bool release){
        held=down;
        if(scrolling){
            first=std::clamp(int(std::round((my-146-thumbOffset)*total/459.)),0,total-rows);
            if(!held)scrolling=false;
        }
        if(drag<0)return;
        dragging|=std::hypot(mx-startX,my-startY)>4.;
        if(release&&dragging){
            int key=targetKey();
            if(key>=0&&draft.bindSkill(Forge::Warlord::Id(drag),key)){
                focusSkill(drag);query(TEXT(""));
                notice=TEXT("단축키를 변경했습니다. 기존 스킬 투자는 유지됩니다.");
            }else if(key>=0)notice=TEXT("일반 스킬은 QWER·ASDF에, 각성기는 V에 배치하세요.");
            swap=-1;
        }
        if(!held||release)cancelDrag();
    }
    bool open=false,commit=false,shift=false;
    int tab=Skills,skill=0,stoneSlot=0,track=0,node=0,swap=-1,modal=0;
    int gemSelection=0,gemPage=0,gemFilter=-1,gemScroll=0;
    bool gemMenu=false,equippedFirst=true;
    double mx=-1,my=-1;
    int click=0;
    FString notice,buffer;

    void begin(const Forge::Setup& setup){
        *this=FArkPanel{};
        draft=setup;open=true;selectProfile(draft.page());
    }
    void selectTab(int n){
        tab=n;notice.Reset();swap=-1;gemMenu=false;cancelDrag();
    }
    void selectProfile(int n){
        draft.select(n);cancelDrag();swap=-1;notice.Reset();query(TEXT(""));
        skill=int(draft.ability(draft.profile().order[0]));first=std::clamp(skill-4,0,total-rows);
        gemMenu=false;gemFilter=-1;gemSelection=gemPage=0;
    }
    void showCode(int mode){
        gemMenu=false;cancelDrag();
        modal=mode;notice.Reset();buffer.Reset();
        if(mode==2){
            auto data=Forge::SkillCode::encode(draft);
            buffer=UTF8_TO_TCHAR(data.c_str());
        }
    }
    void copy(){
        FPlatformApplicationMisc::ClipboardCopy(*buffer);
        notice=TEXT("스킬 코드를 복사했습니다.");
    }
    void paste(){
        FString value;
        FPlatformApplicationMisc::ClipboardPaste(value);
        if(value.Len()>512){notice=TEXT("코드 길이를 확인하세요.");buffer.Reset();return;}
        value.ReplaceInline(TEXT("\n"),TEXT(""));
        value.ReplaceInline(TEXT("\r"),TEXT(""));
        value.ReplaceInline(TEXT(" "),TEXT(""));
        buffer=value.TrimStartAndEnd().ToUpper();notice.Reset();
        if(buffer.Len()>150){notice=TEXT("코드 길이를 확인하세요.");buffer.Reset();}
    }
    void importCode(){
        if(!buffer.StartsWith(TEXT("WLD1-"))){
            notice=TEXT("연습판 전용 WLD1- 코드만 지원합니다. 기존 설정은 유지됩니다.");return;
        }
        review=draft;
        if(!Forge::SkillCode::apply(review,TCHAR_TO_UTF8(*buffer))){
            notice=TEXT("코드 길이와 내용을 확인하세요. 변경된 설정은 없습니다.");return;
        }
        showReview(true);
    }
    void showReview(bool fromCode=false){
        importing=fromCode;
        if(!fromCode)review=draft;
        modal=3;reviewTab=0;cancelDrag();gemMenu=false;notice.Reset();
    }
    void back(){
        modal=(modal==3&&importing)?1:0;
        notice.Reset();
    }
    void acceptReview(){
        draft=review;modal=0;selectProfile(draft.page());selectTab(Skills);
        if(importing)notice=TEXT("코드를 불러왔습니다. 적용을 누르면 저장됩니다.");
        else commit=true;
    }
    bool hover(double x,double y,double w,double h)const{
        return mx>=x&&mx<x+w&&my>=y&&my<y+h;
    }
    int hit(double x,double y,double w,double h){
        if(!click||!hover(x,y,w,h))return 0;
        int result=click;click=0;notice.Reset();return result;
    }
    bool input(APlayerController* pc){
        if(commit){commit=false;return true;}
        auto tap=[&](const FKey& k){return pc->WasInputKeyJustPressed(k);};
        auto down=[&](const FKey& k){return pc->IsInputKeyDown(k);};
        int32 w,h;float x,y;
        pc->GetViewportSize(w,h);
        shift=down(EKeys::LeftShift)||down(EKeys::RightShift);
        bool ctrl=down(EKeys::LeftControl)||down(EKeys::RightControl);
        mx=my=-1;click=0;gemScroll=0;
        if(w>0&&h>0&&pc->GetMousePosition(x,y)){
            double sc=std::min(w/1440.,h/810.);
            mx=(x-w*.5)/sc+616;my=(y-h*.5)/sc+346;
            click=tap(EKeys::LeftMouseButton)?1:tap(EKeys::RightMouseButton)?-1:0;
        }
        pointer(down(EKeys::LeftMouseButton),pc->WasInputKeyJustReleased(EKeys::LeftMouseButton));
        if(tap(EKeys::Escape)){if(drag>=0||scrolling){cancelDrag();swap=-1;}else if(modal)back();else if(gemMenu)gemMenu=false;else open=false;return false;}
        if(modal==3){
            if(tap(EKeys::Enter))acceptReview();
            if(tap(EKeys::Tab))reviewTab=(reviewTab+1)%4;
            return false;
        }
        if(gemMenu)return false;
        if(ctrl&&tap(EKeys::V)){showCode(1);paste();return false;}
        if(ctrl&&tap(EKeys::C)){showCode(2);copy();return false;}
        if(modal){
            if(tap(EKeys::Enter)){if(modal==1)importCode();else copy();}
            if(modal==1){
                if(tap(EKeys::BackSpace)||tap(EKeys::Delete))notice.Reset();
                if(tap(EKeys::BackSpace)&&!buffer.IsEmpty())buffer.LeftChopInline(1);
                if(tap(EKeys::Delete))buffer.Reset();
                static const FKey numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
                if(buffer.Len()<150){
                    for(int n=0;n<10;++n)if(tap(numbers[n]))buffer.AppendChar(TCHAR('0'+n));
                    for(TCHAR c='A';c<='Z';c++)if(tap(FKey(FName(*FString::Chr(c)))))buffer.AppendChar(c);
                    if(tap(EKeys::Hyphen))buffer.AppendChar('-');
                }
            }
            return false;
        }
        if(tap(EKeys::Period)||tap(EKeys::K)||((down(EKeys::LeftAlt)||down(EKeys::RightAlt))&&tap(EKeys::Z))){
            open=false;return false;
        }
        if(tap(EKeys::Enter)){showReview();return false;}
        if(tap(EKeys::Tab))selectProfile((draft.page()+1)%3);
        const FKey buttons[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int n=0;n<5;n++)if(tap(buttons[n]))selectTab(n);
        if(tap(EKeys::F)){draft.resetPage();selectProfile(draft.page());}
        if(tap(EKeys::M)){selectProfile(2);draft.resetPage();}
        if(tab==Gems&&!gemMenu&&hover(880,145,330,478))
            gemScroll=int(tap(EKeys::MouseScrollDown))-int(tap(EKeys::MouseScrollUp));
        if(tab==Skills||tab==Runes){
            if(hover(424,145,432,462)&&drag<0)
                first=std::clamp(first+2*(int(tap(EKeys::MouseScrollDown))-int(tap(EKeys::MouseScrollUp))),0,total-rows);
            if(tap(EKeys::Up)||tap(EKeys::Down)){
                int row=0;
                while(row<total&&int(rowId(row))!=skill)++row;
                focusSkill(int(rowId(std::clamp(row+(tap(EKeys::Up)?-1:1),0,total-1))));
            }
            int i=draft.slotOf(Forge::Warlord::Id(skill));
            if(i>=0&&i!=8){
                if(tap(EKeys::Left))draft.profile().level(i,-1);
                if(tap(EKeys::Right)&&!draft.profile().level(i,1))notice=TEXT("스킬 포인트 또는 레벨 상한을 확인하세요.");
            }
        }
        return false;
    }
};

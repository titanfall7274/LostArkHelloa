#pragma once
#include "Encounter.h"
#include <string_view>

namespace Forge {
// Share only a single playable profile. No account identifiers, files or commands.
struct SkillCode {
    static constexpr std::string_view alphabet="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static constexpr std::string_view prefix="WLD1-";
    static constexpr size_t extraSize=Warlord::slotCount+9*3;
    static std::string encode(const Setup& setup,bool forceExtended=false){
        std::string data(prefix);
        auto put=[&](int n){data+=alphabet[n];};
        put(setup.page());put(!setup.blue&&setup.nell);
        auto copy=setup.profile();copy.fields(put);
        auto& branches=setup.tree[setup.page()];
        for(int i=0;i<8;i++)for(int n:branches[i])put(n);
        if(forceExtended||setup.extended()){
            for(int n:copy.layout)put(n);
            for(int i=9;i<Warlord::slotCount;i++){
                auto& t=branches[i];
                int n=(((copy.levels[i]-1)*4+copy.gems[i])*RuneCount+int(copy.runes[i]))*18+(t[0]*3+t[1])*2+t[2];
                put(n/1296);put(n/36%36);put(n%36);
            }
        }
        addCheck(data);
        return data;
    }
    static bool apply(Setup& target,std::string_view data){
        const size_t base=encode(Setup{}).size();
        if((data.size()!=base&&data.size()!=base+extraSize)||data.substr(0,prefix.size())!=prefix)return false;
        std::string body(data.substr(0,data.size()-2));addCheck(body);
        if(body!=data||data.find_first_not_of(alphabet,prefix.size())!=std::string_view::npos)return false;
        size_t cursor=prefix.size();
        auto read=[&](){return int(alphabet.find(data[cursor++]));};
        int page=read(),alternate=read();
        if(page>2||alternate>1||(page&&alternate))return false;
        Setup next=target;next.select(page);
        if(!page)next.nell=alternate!=0;
        auto& c=next.profile();
        c=Coordination{};
        c.fields([&](int& n){n=read();});
        auto& branches=next.tree[page];
        for(auto& branch:branches)for(int& n:branch)n=0;
        for(int i=0;i<8;i++)
            for(int j=0;j<3;j++)if((branches[i][j]=read())>(j==2?1:2))return false;
        if(data.size()>base){
            for(int& n:c.layout)n=read();
            for(int i=9;i<Warlord::slotCount;i++){
                int n=read();n=n*36+read();n=n*36+read();
                auto& t=branches[i];
                t[2]=n%2;n/=2;t[1]=n%3;n/=3;t[0]=n%3;n/=3;
                c.runes[i]=Rune(n%RuneCount);n/=RuneCount;
                c.gems[i]=n%4;c.levels[i]=1+n/4;
            }
        }
        if(!c.valid())return false;
        target=next;
        return true;
    }
    static std::string save(const Setup& setup){
        Setup copy=setup;
        bool extended=false;
        for(int i=0;i<3;i++){copy.select(i);extended|=copy.extended();}
        copy.select(setup.page());
        std::string file=extended?"CFB3":"CFB2";
        file+=char('0'+copy.page());
        file+=char('0'+copy.belt.support);
        file+=char('0'+copy.belt.timeStop);
        for(int i=0;i<3;i++){copy.select(i);file+=encode(copy,extended);}
        return file;
    }
    static bool load(Setup& setup,std::string_view file){
        Setup next;
        bool extended=file.substr(0,4)=="CFB3";
        if(!extended&&file.substr(0,4)!="CFB2")return legacy(setup,file);
        const size_t size=encode(next,extended).size();
        if(file.size()!=7+size*3||file[4]<'0'||file[4]>'2'||file[5]<'0'||file[5]>'1'||file[6]<'0'||file[6]>'1')return false;
        for(int i=0;i<3;i++)
            if(!apply(next,file.substr(7+i*size,size))||next.page()!=i)return false;
        next.select(file[4]-'0');
        next.belt={file[5]=='1',file[6]=='1'};
        setup=next;
        return true;
    }
private:
    // Two printable check digits catch accidental edits during copy and paste.
    static void addCheck(std::string& code){
        int n=0;
        for(unsigned char c:code)n=(n*37+c)%1291;
        code+=alphabet[n/36];code+=alphabet[n%36];
    }
    static bool legacy(Setup& setup,std::string_view s){
        if((s.size()!=49&&s.size()!=50&&s.size()!=84)||s[0]>'1'||s.find_first_not_of("0123456789")!=s.npos)return false;
        Setup next;next.select(s[0]-'0');
        int k=1;
        for(int n=0;n<2;++n)for(int i=0;i<8;i++)
            for(int t=0;t<3;++t)if((next.tree[n][i][t]=s[k++]-'0')>(t==2?1:2))return false;
        if(s.size()>=50)next.nell=s[49]=='1';
        if(s.size()==84){
            next.belt={s[50]=='1',s[51]=='1'};k=52;
            for(int n=0;n<2;n++){
                int stats[4]={},sum=0;
                for(int& v:stats){for(int j=0;j<4;j++)v=v*10+s[k++]-'0';sum+=v;}
                if(!sum||sum>2200)continue;
                auto& p=next.profiles[n].ark;
                for(int j=0;j<6;++j)p.evolution[j]=0;
                constexpr int ids[]={0,1,3,5};
                // Apportion the previous ratios over 40 ranks with a cap of 30 per node.
                for(int pt=0;pt<40;pt++){
                    int best=-1;
                    for(int j=0;j<4;++j)if(p.evolution[ids[j]]<30&&
                        (best<0||stats[j]*40-p.evolution[ids[j]]*sum>stats[best]*40-p.evolution[ids[best]]*sum))best=j;
                    p.evolution[ids[best]]++;
                }
            }
        }
        setup=next;return true;
    }
};
}

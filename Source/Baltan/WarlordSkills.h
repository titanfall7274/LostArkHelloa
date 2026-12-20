#pragma once
#include "Encounter.h"

// DB order and base cooldowns are independent of preset slot order and simulator balance.
// https://lostark.inven.co.kr/dataninfo/skill/?reqjob=104
namespace Forge::Warlord {
struct Entry {
    int code;
    const TCHAR *name,*type,*baseCooldown,*group,*file;
    bool excluded;
};
inline constexpr Entry entries[]={
    {1703001, TEXT("날카로운 창"), TEXT("일반"), TEXT("5초"), TEXT("랜스"), TEXT("Skills/SharpLance.png"), false},
    {1707001, TEXT("라이징 스피어"), TEXT("일반"), TEXT("9초"), TEXT("랜스"), TEXT("Skills/RisingSpear.png"), false},
    {1706001, TEXT("파이어 불릿"), TEXT("일반"), TEXT("7초"), TEXT("랜스"), TEXT("Skills/FireBullet.png"), false},
    {1708001, TEXT("대쉬 어퍼 파이어"), TEXT("콤보"), TEXT("16초"), TEXT("랜스"), TEXT("Skills/DashUpperFire.png"), false},
    {1721001, TEXT("차지 스팅거"), TEXT("차지"), TEXT("30초"), TEXT("랜스"), TEXT("Skills/ChargedStinger.png"), false},
    {1719001, TEXT("카운터 스피어"), TEXT("일반"), TEXT("20초"), TEXT("랜스"), TEXT("Skills/CounterSpear.png"), false},
    {1716001, TEXT("스피어 샷"), TEXT("일반"), TEXT("18초"), TEXT("랜스"), TEXT("Skills/SpearShot.png"), false},
    {1720001, TEXT("버스트 캐넌"), TEXT("홀딩"), TEXT("30초"), TEXT("랜스"), TEXT("Skills/BurstCannon.png"), false},
    {1715001, TEXT("방패 밀치기"), TEXT("콤보"), TEXT("8초"), TEXT("일반"), TEXT("Skills/ShieldBash.png"), false},
    {1704001, TEXT("배쉬"), TEXT("일반"), TEXT("10초"), TEXT("일반"), TEXT("Skills/Bash.png"), false},
    {1711001, TEXT("리프 어택"), TEXT("지점"), TEXT("16초"), TEXT("일반"), TEXT("Skills/LeapAttack.png"), false},
    {1714001, TEXT("가디언의 낙뢰"), TEXT("일반"), TEXT("20초"), TEXT("일반"), TEXT("Skills/LightningBlast.png"), false},
    {1709001, TEXT("갈고리 사슬"), TEXT("일반"), TEXT("24초"), TEXT("일반"), TEXT("Skills/HookChain.png"), false},
    {1705001, TEXT("방패 돌진"), TEXT("홀딩"), TEXT("16초"), TEXT("일반"), TEXT("Skills/ShieldCharge.png"), false},
    {1718001, TEXT("증오의 함성"), TEXT("일반"), TEXT("24초"), TEXT("일반"), TEXT("Skills/ShoutOfHatred.png"), false},
    {1710001, TEXT("방패 격동"), TEXT("일반"), TEXT("12초"), TEXT("일반"), TEXT("Skills/ShieldShock.png"), false},
    {1713001, TEXT("넬라시아의 기운"), TEXT("일반"), TEXT("40초"), TEXT("일반"), TEXT("Skills/Nell.png"), false},
    {1723001, TEXT("실드 대시"), TEXT("일반"), TEXT("45초"), TEXT("초각성 스킬"), TEXT("Skills/ShieldDash.png"), true},
    {1724001, TEXT("풀배럴 캐넌"), TEXT("차지"), TEXT("1분 15초"), TEXT("초각성 스킬"), TEXT("Skills/FullBarrelCannon.png"), true},
    {1717001, TEXT("가디언의 수호"), TEXT("일반"), TEXT("5분"), TEXT("각성기"), TEXT("Skills/Guardian.png"), false},
    {1725001, TEXT("수호의 맹세"), TEXT("일반"), TEXT("5분"), TEXT("초각성기"), TEXT("Skills/OathOfProtection.png"), true},
    {1722001, TEXT("심판의 창"), TEXT("일반"), TEXT("5분"), TEXT("각성기"), TEXT("Skills/JudgmentSpear.png"), false},
    {1726001, TEXT("정의 실현"), TEXT("일반"), TEXT("5분"), TEXT("초각성기"), TEXT("Skills/Justice.png"), true},
    {1780001, TEXT("방어 태세"), TEXT("토글"), TEXT("2초"), TEXT("아이덴티티"), TEXT("Skills/DefensiveStance.png"), false},
    {1782001, TEXT("전장의 방패"), TEXT("토글"), TEXT("1분 30초"), TEXT("아이덴티티"), TEXT("Skills/BattlefieldShield.png"), false},
    {1783101, TEXT("진격 태세"), TEXT("토글"), TEXT("2초"), TEXT("아이덴티티"), TEXT("Skills/AssaultStance.png"), false},
    {1784001, TEXT("전장의 창"), TEXT("일반"), TEXT("28초"), TEXT("아이덴티티"), TEXT("Skills/Spear.png"), false},
};
// Reference/Coordination/Data/Tripods.csv, job 104, tier then position.
inline constexpr const TCHAR* tripods[normalCount][8]={
    {TEXT("진격"),TEXT("관통"),TEXT("대회전"),TEXT("상처"),TEXT("무방비 표적"),TEXT("변칙 공격"),TEXT("멈추지 않는 창격"),TEXT("창격 강화")}, // 날카로운 창
    {TEXT("돌진"),TEXT("빠른 준비"),TEXT("기습공격"),TEXT("강화된 일격"),TEXT("화염창"),TEXT("낙뢰"),TEXT("대지파편"),TEXT("연쇄폭발")}, // 라이징 스피어
    {TEXT("단단한 갑옷"),TEXT("행운의 기회"),TEXT("마력 조절"),TEXT("부위파괴 강화"),TEXT("보호막"),TEXT("약점 노출"),TEXT("공격창출"),TEXT("한방포격")}, // 파이어 불릿
    {TEXT("빠른 준비"),TEXT("탁월한 기동성"),TEXT("날렵한 움직임"),TEXT("강화된 일격"),TEXT("약점 포착"),TEXT("넓은 타격"),TEXT("창격 강화"),TEXT("멈추지 않는 포성")}, // 대쉬 어퍼 파이어
    {TEXT("마력 조절"),TEXT("약점 포착"),TEXT("단단한 갑옷"),TEXT("부위파괴 강화"),TEXT("차지 강화"),TEXT("강인함"),TEXT("라이트닝 차지"),TEXT("라스트 차지")}, // 차지 스팅거
    {TEXT("재빠른 손놀림"),TEXT("단단한 갑옷"),TEXT("뇌진탕"),TEXT("빠른 준비"),TEXT("강화된 일격"),TEXT("약점 포착"),TEXT("폭격창"),TEXT("뇌격창")}, // 카운터 스피어
    {TEXT("단단한 갑옷"),TEXT("날렵한 움직임"),TEXT("강인함"),TEXT("강화된 일격"),TEXT("약점 포착"),TEXT("부위파괴 강화"),TEXT("폭멸창"),TEXT("근접폭발")}, // 스피어 샷
    {TEXT("관통탄"),TEXT("확산탄"),TEXT("고폭탄"),TEXT("정밀한 포격"),TEXT("확정된 공격"),TEXT("과충전"),TEXT("회전포격"),TEXT("집중포화")}, // 버스트 캐넌
    {TEXT("약점 노출"),TEXT("방어 준비"),TEXT("날렵한 움직임"),TEXT("방패 강화"),TEXT("충격 방패"),TEXT("약점 포착"),TEXT("추가 타격"),TEXT("방패 찍기")}, // 방패 밀치기
    {TEXT("약점 노출"),TEXT("날렵한 움직임"),TEXT("전격 배쉬"),TEXT("충격 방패"),TEXT("뇌진탕"),TEXT("방패 강화"),TEXT("강인함"),TEXT("메아리")}, // 배쉬
    {TEXT("강화된 일격"),TEXT("빠른 준비"),TEXT("탁월한 기동성"),TEXT("대지진"),TEXT("전류지대"),TEXT("충격파"),TEXT("낮은 충격"),TEXT("도약")}, // 리프 어택
    {TEXT("마력 조절"),TEXT("빠른 준비"),TEXT("약점 포착"),TEXT("강인함"),TEXT("강인한 일격"),TEXT("넓은 타격"),TEXT("번개 줄기"),TEXT("감전")}, // 가디언의 낙뢰
    {TEXT("빠른 준비"),TEXT("마력 조절"),TEXT("강화된 일격"),TEXT("날카로운 사슬"),TEXT("족쇄"),TEXT("약육강식"),TEXT("넓은 타격"),TEXT("도발")}, // 갈고리 사슬
    {TEXT("단단한 갑옷"),TEXT("빠른 준비"),TEXT("강화된 일격"),TEXT("넓은 타격"),TEXT("보호막"),TEXT("가벼운 발걸음"),TEXT("끝나지 않은 공격"),TEXT("파괴 전차")}, // 방패 돌진
    {TEXT("마력 조절"),TEXT("넓은 타격"),TEXT("방어 준비"),TEXT("도발 유지"),TEXT("약육강식"),TEXT("보호막"),TEXT("약점 노출"),TEXT("고함")}, // 증오의 함성
    {TEXT("빠른 준비"),TEXT("날렵한 움직임"),TEXT("충격 방패"),TEXT("넓은 타격"),TEXT("지진"),TEXT("방어 준비"),TEXT("진동하는 방패"),TEXT("강습")}, // 방패 격동
    {TEXT("가벼운 발걸음"),TEXT("마력 조절"),TEXT("빠른 준비"),TEXT("효과 증대"),TEXT("정화의 함성"),TEXT("효과 유지"),TEXT("리더쉽"),TEXT("생존")}, // 넬라시아의 기운
};
constexpr int count=int(Id::Count);
static_assert(sizeof(entries)/sizeof(*entries)==count);
inline Id ability(const Setup& setup,int i){
    return setup.ability(i);
}
inline const Entry& entry(const Setup& setup,int i){return entries[int(ability(setup,i))];}
}

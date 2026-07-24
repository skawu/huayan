#include "HistoryRepository.h"
#include "HistoryServiceImpl.h"
#include <huayan/domain/storage/HistoryModels.h>
#include <cassert>
#include <iostream>
#include <memory>

using namespace huayan::domain::storage;
using namespace huayan::infrastructure::storage;
static int p=0,f=0;
#define C(c,m) do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)

int main()
{
    auto repo=std::make_shared<HistoryRepository>("./_test_history_data");
    HistoryServiceImpl svc(repo);

    svc.recordAlarm("i1","a1",R"({"msg":"overheat"})");
    svc.recordAlarm("i1","a2",R"({"msg":"low pressure"})");
    svc.recordTrend("i1","t1",R"({"val":25.0})");
    svc.recordAction("i2","act1",R"({"cmd":"stop"})");

    // 按类型查询
    HistoryQuery qAlarm; qAlarm.type=RecordType::alarm; qAlarm.limit=100;
    auto alarms=svc.query(qAlarm);
    C(alarms.size()==2,"2 alarm records");
    C(alarms[0].sourceId=="a1","alarm a1");

    HistoryQuery qTrend; qTrend.type=RecordType::trend; qTrend.limit=100;
    auto trends=svc.query(qTrend);
    C(trends.size()==1,"1 trend record");

    // 按实例过滤
    HistoryQuery qInst; qInst.instanceId="i2"; qInst.type=RecordType::action; qInst.limit=100;
    auto acts=svc.query(qInst);
    C(acts.size()==1,"1 action for i2");

    // 全量
    HistoryQuery qAll; qAll.type=RecordType::alarm; qAll.limit=100;
    auto all=svc.query(qAll);
    C(all.size()==2,"2 alarm total");

    std::cout<<"History service tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;
    return f>0?1:0;
}

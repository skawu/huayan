#include "BindingRepository.h"
#include "BindingServiceImpl.h"
#include <huayan/domain/runtime/RuntimeModels.h>
#include <cassert>
#include <iostream>
#include <memory>
#include <map>

using namespace huayan::domain::runtime;
using namespace huayan::infrastructure::runtime;
static int p=0,f=0;
#define C(c,m) do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)

int main()
{
    auto repo=std::make_shared<BindingRepository>("./_test_binding_data");
    BindingServiceImpl svc(repo);

    // 注册颜色绑定
    auto b1=svc.registerFromModel("inst-1","PressureColor","pressure","color");
    C(!b1.bindingId.empty(),"registered");
    C(b1.bindingName=="PressureColor","name");
    C(b1.outputType=="color","type color");

    // 注册显隐绑定
    svc.registerFromModel("inst-1","PumpVisible","pump_status","visible");

    // 列表
    auto list=repo->listBindings("inst-1");
    C(list.size()==2,"2 bindings for inst-1");

    // 求解
    std::map<std::string,std::string> vals{{"pressure","normal"}};
    auto out=svc.resolve(b1.bindingId,vals);
    C(out.bindingId==b1.bindingId,"resolve correct binding");
    C(out.value=="normal","value resolved from input");

    // 不存在的表达式
    std::map<std::string,std::string> emptyVals{};
    auto out2=svc.resolve(b1.bindingId,emptyVals);
    // 表达式不在 stateValues 中 → expression as-is fallback

    // 不存在 binding
    std::map<std::string,std::string> dummy{{"x","1"}};
    auto out3=svc.resolve("no-such-binding",dummy);
    C(out3.success==false,"missing binding returns fail");

    // 按实例筛选
    svc.registerFromModel("inst-2","MotorSpeed","speed","text");
    auto i2=repo->listBindings("inst-2");
    C(i2.size()==1,"inst-2 has 1 binding");
    auto all=repo->listBindings();
    C(all.size()==3,"3 bindings total");

    std::cout<<"Binding service tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;
    return f>0?1:0;
}

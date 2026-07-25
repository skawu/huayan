#include <huayan/domain/runtime/RuntimeModels.h>
#include <cassert>
#include <iostream>

using namespace huayan::domain::runtime;
static int p=0,f=0;
#define C(c,m) do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)

int main()
{
    RuntimeBinding b;
    b.bindingId="b1";b.bindingName="PressureColor";b.instanceId="i1";
    b.inputExpression="pressure";b.outputProperty="color";b.outputType="color";b.status="active";
    C(b.bindingName=="PressureColor","name");
    C(b.outputType=="color","output type color");

    BindingInput in;
    in.bindingId="b1";in.stateValues["pressure"]="normal";
    C(in.stateValues["pressure"]=="normal","input value");

    BindingOutput out;
    out.bindingId="b1";out.property="color";out.value="#00ff00";out.success=true;
    C(out.success==true,"output success");
    C(out.value=="#00ff00","output green");

    BindingEvaluation ev;
    ev.evaluationId="be1";ev.bindingId="b1";ev.success=true;ev.outputValue="#00ff00";
    C(ev.success==true,"eval success");

    // 多种输出类型
    RuntimeBinding b2;
    b2.bindingId="b2";b2.outputType="visible";
    C(b2.outputType=="visible","visible binding");
    RuntimeBinding b3;
    b3.bindingId="b3";b3.outputType="animation";
    C(b3.outputType=="animation","animation binding");

    std::cout<<"Binding domain tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;
    return f>0?1:0;
}

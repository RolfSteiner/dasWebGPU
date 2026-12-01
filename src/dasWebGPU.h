#pragma once
#include "dasWebGPU.gen.h"

namespace das {

// a pointer whose pointee is const and which is itself writable: what a `T const *` field is
template <typename T>
TypeDeclPtr wgpuConstPtrType ( ModuleLibrary & lib ) {
    auto type = makeType<T *>(lib);
    type->firstType->constant = true;
    return type;
}

class Module_dasWebGPU : public Module {
public:
    Module_dasWebGPU();
protected:
    virtual bool initDependencies() override;
    void initConsts();
    void initEnums();
    void initStructs();
    void initFunctions();
    void initCallbacks();
public:
    ModuleLibrary lib;
    bool initialized = false;
};

}

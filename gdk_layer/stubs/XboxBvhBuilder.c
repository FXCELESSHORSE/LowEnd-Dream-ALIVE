#include "gdk_compat.h"

void* __stdcall Bvh_Ctor(void* self, void* dev, int flag) { (void)dev; (void)flag; return self; }
void __stdcall Bvh_Dtor(void* self) { (void)self; }
void __stdcall Bvh_BuildBatched(void* self, void* cl, uint32_t cnt, const void* desc) { (void)self; (void)cl; (void)cnt; (void)desc; }
void __stdcall Bvh_Copy(void* self, void* cl, uint64_t dst, uint64_t src, int mode) { (void)self; (void)cl; (void)dst; (void)src; (void)mode; }
void __stdcall Bvh_PrebuildInfo(void* self, const void* in, const void* st, void* outInfo) {
    (void)self; (void)in; (void)st;
    if (outInfo) { uint64_t* q = (uint64_t*)outInfo; *(q+0)=65536; *(q+1)=65536; *(q+2)=65536; }
}
HRESULT __stdcall Bvh_Rehydrate(void* self, void* cl, uint32_t cnt, const void* desc, const uint64_t* ptrs) { (void)self; (void)cl; (void)cnt; (void)desc; (void)ptrs; return 0; }
void __stdcall Bvh_SetMorton(void* self, int flag) { (void)self; (void)flag; }
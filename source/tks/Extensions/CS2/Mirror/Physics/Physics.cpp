#include "Physics.hpp"

using CGameTrace_InitForParticle_t = void(*)(CS2::CGameTrace*);
static CGameTrace_InitForParticle_t pCGameTrace_InitForParticle = nullptr;

CS2::CGameTrace::CGameTrace() {
    shape_attributes.interacts_as = 0;
    shape_attributes.interacts_with = 0;
    shape_attributes.interacts_exclude = 0;
    shape_attributes.entity_id = 0;
    shape_attributes.owner_id = 0xFFFFFFFFu;
    shape_attributes.hierarchy_id = 0;
    shape_attributes.collision_group = 0;
    shape_attributes.collision_function_mask = 0;
    shape_attributes.unk = 0x07000000u;
    pCGameTrace_InitForParticle(this);
}

bool Physics::Init() {

    this->SubscribeSync("Hook/LoadLibraryExW/particles.dll", [](auto&&...) {
        auto particles_dll = tks::Memory::DllModule(L"particles.dll");
        pCGameTrace_InitForParticle = (CGameTrace_InitForParticle_t)particles_dll.GetTextRegion()
            .FindRegion(CS2::Signatures::Physics::CGameTrace_InitForParticle).Data();
        });

    return true;
}
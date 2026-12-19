#pragma once
#include <Intro/CSModuleBase.hpp>
#include <CS2Math/dxmext.hpp>
#include <Game/CSUtils/CUtlVector.hpp>

namespace CS2 {
    namespace {
        using Vector = DirectX::XMFLOAT3;
        using Vector4D = DirectX::XMFLOAT4;
    }

    struct CTransform {
        Vector4D position;
        Vector4D rotation;
    };

    struct CRnCollisionAttr {
        uint64_t interacts_as;            // 0x00
        uint64_t interacts_with;          // 0x08
        uint64_t interacts_exclude;       // 0x10
        uint32_t entity_id;               // 0x18
        uint32_t owner_id;                // 0x1C
        uint16_t hierarchy_id;            // 0x20
        uint8_t  collision_group;         // 0x22
        uint8_t  collision_function_mask; // 0x23
        uint32_t unk;               // 0x24 .. 0x27
    };

    struct CPhysSurfacePropertiesPhysics {
        float fraction;
        float elasticity;
        float density;
        float thickness;
        float soft_contact_frequency;
        float soft_contact_damping_ratio;
    };

    struct CPhysSurfacePropertiesVehicle {
        float wheel_drag;
        float wheel_friction_scale;
    };

    struct CPhysSurfacePropertiesSoundNames {
        const char* impact_soft;
        const char* impact_hard;
        const char* scrape_smooth;
        const char* scrape_rough;
        const char* bullet_impact;
        const char* rolling;
        const char* break_sound;
        const char* strain;
        const char* melee_impact;
        const char* push_off;
        const char* skid_stop;
        const char* resonant;
    };

    struct CPhysSurfacePropertiesAudio {
        float reflectivity;
        float hardness_factor;
        float roughness_factor;
        float rough_threshold;
        float hard_threshold;
        float hard_velocity_threshold;
        float static_impact_volume;
        float occlusion_factor;
    };

    struct CSurfaceProperties {
        const char* name;
        uint32_t name_hash;
        uint32_t base_name_hash;
        int32_t list_index;
        int32_t base_list_index;
        bool hidden;
        const char* description;
        CPhysSurfacePropertiesPhysics physics;
        CPhysSurfacePropertiesVehicle vehicle_params;
        CPhysSurfacePropertiesSoundNames audio_sounds;
        CPhysSurfacePropertiesAudio audio_params;
    };

    struct CHitbox{};
    struct CShape{};
    struct CBody{};

    struct CGameTrace {
        CSurfaceProperties* surface_prop;
        C_CSPlayerPawn* entity;
        CHitbox* hitbox;
        CBody* body;
        CShape* shape;
        uint64_t contents;
        CTransform body_transform;
        CRnCollisionAttr shape_attributes;
        Vector start_pos;
        Vector end_pos;
        Vector hit_normal;
        Vector hit_point;
        float hit_offset;
        float fraction;
        int triangle;
        int shape_index;
        int16_t hitbox_bone_index;
        uint8_t ray_type;
        bool start_in_solid;
        bool exact_hit_point;
        
        CGameTrace();
    };
}

class Physics final :public CSModule<Physics> {
    bool Init()override;
};
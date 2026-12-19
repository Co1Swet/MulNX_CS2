#pragma once
#include <tks/Utils/WinExt/WinExt.hpp>

namespace CS2::Signatures {
    namespace Memory {
        inline constexpr tks::Memory::Pattern engine2_Free("48 8B 05 ?? ?? ?? ?? 48 8B D1 48 8B 08 48 8B 01 48 FF 60 18");
    }
    namespace GameEvent {
        inline constexpr tks::Memory::Pattern Pos_FireEventsClientSide_AcquiredLock("C7 44 24 ?? 00 00 00 00 33 D2 48 8B CE");
        inline constexpr tks::Memory::Pattern Pos_FireEventsClientSide_BeforeNormalRelease("FF 50 50 48 8B 7C 24 60 B8 FF FF 00 00 66 01 43 04 75 1E C7");
    }
    namespace Engine {
        inline constexpr tks::Memory::Pattern Pos_Call_CInputService_ProcessCommands("E8 ?? ?? ?? ?? 4C 8B BC 24 ?? ?? 00 00 45 84 ED");
        inline constexpr tks::Memory::Pattern Pos_DemoSkipFinish("C7 87 ?? ?? ?? ?? FF FF FF FF 48 C7 87 ?? ?? ?? ?? FF FF FF FF FF 15");
    }
    namespace Utils {
        inline constexpr tks::Memory::Pattern CSHashString("48 83 EC 28 45 8B D0 4C 8B C9 48 83 FA 04 0F 82 ?? ?? ?? ?? 0F B6 09 48 89 5C 24 20 8D 41 BF 3C 19 77 03 80 C1 20");
        inline constexpr tks::Memory::Pattern CUtlString_Assign("48 89 5C 24 10 57 48 83 EC 20 48 8B 41 18 49 8B F8 48 8B D9 4C 3B C0 77 34");
        inline constexpr tks::Memory::Pattern SetGlowColor("40 53 48 83 EC 20 48 8B D9 48 83 C1 40 39 11 74 02 89 11 E8 ?? ?? ?? ?? 48 8B 4B 18 48 85 C9");
        inline constexpr tks::Memory::Pattern GetDecoratedPlayerName("48 8B 01 FF 50 10 48 8B ?? 48 85 C0 0F 84 ?? ?? ?? ?? 80 38 00");
    }
    namespace Console {
        namespace CCommand {
            inline constexpr tks::Memory::Pattern Func_Init("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 20 33 ED 48 8D B1");
            inline constexpr tks::Memory::Pattern Func_Tokenize("48 89 6C 24 20 4C 89 44 24 18 56 57 41 54 41 56 41 57");
        }
        inline constexpr tks::Memory::Pattern TrySetConVarValueFromString("48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 4C 8B 59 08");
    }
    namespace Entity {
        inline constexpr tks::Memory::Pattern Func_AddEntity("48 89 74 24 10 57 48 83 EC 20 41 B9 FF 7F 00 00 41 8B C0 41 23 C1 48 8B F2 41 83 ?? ?? 48 8B F9 44 0F 45 C8 41 81 F9 ?? ?? ?? ?? 73 0D");
        inline constexpr tks::Memory::Pattern Func_RemoveEntity("48 89 74 24 10 57 48 83 EC 20 41 B9 FF 7F 00 00 41 8B C0 41 23 C1 48 8B F2 41 83 ?? ?? 48 8B F9 44 0F 45 C8 41 81 F9 ?? ?? ?? ?? 73 08");
    }
    namespace World {
        inline constexpr tks::Memory::Pattern Pos_LeaCCamPathfindNodeNetwork("48 8D 05 ?? ?? ?? ?? 4C 0F 44 D0 C7 41 28");
        inline constexpr tks::Memory::Pattern Func_BuildCameraPathPointSet("4C 89 44 24 18 48 89 54 24 10 48 89 4C 24 08 55 53 56 41 55 41 57 48 8D 6C 24 C0");
    }
    namespace Physics {
        inline constexpr tks::Memory::Pattern Pos_PhysicsCreated("48 8B 4C 24 30 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01");
        inline constexpr tks::Memory::Pattern CGameTrace_InitForParticle("40 55 41 55 41 57 48 83 EC 30 4C 8B 3D");
    }
    namespace View {
        inline constexpr tks::Memory::Pattern Pos_ClientModeCSNormal_CallIsPlayingDemo("48 8B 0D ?? ?? ?? ?? 48 8B 01 FF 90 ?? ?? ?? ?? 0F 57 FF 84 C0 74 5E");
    }
    namespace Render {
        inline constexpr tks::Memory::Pattern Pos_Call_Present("FF 50 40 80 7C 24 ?? 00 44 8B E0 74 10");
        inline constexpr tks::Memory::Pattern Func_SoftwareCommandList_Commit("48 89 5C 24 18 48 89 6C 24 20 56 57 41 54 48 83 EC 30 45 33 E4");
        // "#%s/%s/LayerClear"
        inline constexpr tks::Memory::Pattern Pos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear("F6 83 ?? ?? ?? ?? 04 48 8B ?? ?? 74 3F");
        // "UpdateBuffers"
        inline constexpr tks::Memory::Pattern Pos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers("49 8B 14 24 8B 82 ?? ?? ?? ?? 44 8B 82");
        inline constexpr tks::Memory::Pattern RenderService_OnClientOutput("4C 8B DC 49 89 5B ?? 49 89 6B ?? 49 89 73 ?? 57 41 56");
    }
    namespace Steam {
        inline constexpr tks::Memory::Pattern GetSteamLocalPlayerUID("40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B 40 ?? 48");
    }
    namespace Projectile {
        inline constexpr tks::Memory::Pattern SetSmokeProps("40 53 48 83 EC ?? 8B 91 ?? ?? ?? ?? 48 8B D9 85 D2 75");
        inline constexpr tks::Memory::Pattern Func_BaseCSGrenadeProjectile_DrawStuff("40 55 53 48 8D 6C 24 ?? 48 81 EC ?? ?? ?? ?? 80 B9");
    }
    namespace ClientPanorama {
        inline constexpr tks::Memory::Pattern FindHudElement("40 53 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B D9 48 85 C0 74 79");
    }
    namespace Hud {
        inline constexpr tks::Memory::Pattern HudDeathNotice_HandlePlayerDeath("48 89 4C 24 08 55 53 41 54 41 57 48 8D AC 24 ?? ?? ?? ?? 48");
        inline constexpr tks::Memory::Pattern CLayoutFile_LoadFromFile("48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8B EC 48 83 EC 60 48 8D 05 ?? ?? ?? ?? 48 C7 45 D0 ?? ?? 00 00 48");

        inline constexpr tks::Memory::Pattern PosTeamID_CmpForHide("66 44 0F 6E D1 45 0F 5B D2 44 0F 2F D0 0F 82 ?? ?? ?? 00");
        inline constexpr tks::Memory::Pattern PosTeamID_xxIt("48 8B 75 ?? 33 FF 41 BC FF FF 00 00");

        namespace TeamCounter {
            inline constexpr tks::Memory::Pattern Func_FillPlayerSlotCache("41 57 F3 0F 10 8C 24 C8 00 00 00");
            inline constexpr tks::Memory::Pattern Pos_UpdatePanoramaSpecTargetVisible("48 8B 48 08 48 8B 01 FF 90 ?? ?? 00 00 B9 68 00 00 00 41 8B 04 0F 39");
            inline constexpr tks::Memory::Pattern Pos_UpdatePanoramaNameVisible("4C 8B 8A ?? ?? 00 00 0F B7 15 ?? ?? ?? ?? 41 FF D1 48 8B 13");
            inline constexpr tks::Memory::Pattern Pos_UpdatePanoramaNameVisible2("FF 90 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? 65 48 8B 04 25 ?? ?? ?? ?? C6 83");
            inline constexpr tks::Memory::Pattern Pos_UpdatePanoramaFullInfoVisible("FF 90 ?? ?? 00 00 E8 ?? ?? ?? ?? 48 8B 5E ?? 48 8B C8");
        }
        namespace DamageReport {
            inline constexpr tks::Memory::Pattern Pos_Check_m_nSendUpdate("41 8B 00 39 41 40 74 3A 89 41 40 48 8B 05 ?? ?? ?? ?? 48 85 C0");
            inline constexpr tks::Memory::Pattern Pos_GettedController("4C 8B E8 48 85 C0 0F 84 ?? ?? ?? ?? 0F B6 88 ?? ?? ?? ?? 80 E9 02");
            inline constexpr tks::Memory::Pattern Func_UpdateDamageReport("41 56 48 83 EC 70 48 8B 05 ?? ?? ?? ?? 4C 8B F1 80 78");
            inline constexpr tks::Memory::Pattern Pos_Call_DispatchClearAllPostRoundDamageReportPanels("E8 ?? ?? ?? ?? 48 8B 6C 24 30 48 8B 5C 24 60 48 83 C4 38");
        }
        inline constexpr tks::Memory::Pattern Pos_CheckFor_HudSpecplayerRoot__visible("65 48 8B 04 25 58 00 00 00 8B 0D ?? ?? ?? ?? 41 BD 68 00 00 00 4C 8B 24 C8");
        inline constexpr tks::Memory::Pattern Pos_CheckFor_HUD__spectating_target("49 8B 86 ?? ?? 00 00 44 0F B6 C2");
        namespace Chat {
            inline constexpr tks::Memory::Pattern Func_EmitChatMsgParams("48 89 4C 24 08 55 41 55 41 56 48 8D AC 24 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8");
            inline constexpr tks::Memory::Pattern Func_EmitRadioMsgParams("48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 70 F3 FF FF");
        }
        namespace DeathPanel {
            inline constexpr tks::Memory::Pattern Pos_DeathPostProcess_GetPlayerPawn("48 8B F0 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 80 79 ?? 00 74 ?? C7 04 3B");
            inline constexpr tks::Memory::Pattern Pos_FillInfo_GetPlayerPawn("48 85 F6 0F 84 ?? ?? ?? ?? 48 39 ?? ?? ?? ?? ?? 0F 85 ?? ?? ?? ?? 44");
            inline constexpr tks::Memory::Pattern Pos_SetShow_GetPlayerPawn("4C 8B F0 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 00 49 8B CE FF 90 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 49 8B 06");
            inline constexpr tks::Memory::Pattern Pos_OnThink_GetPlayerPawn("48 8B F8 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 00 48 8B CF FF 90 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 57 ?? 48");
            inline constexpr tks::Memory::Pattern Func_ShowDeathPanel("40 57 41 56 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 8B F9");
            inline constexpr tks::Memory::Pattern Func_HideDeathPanel("48 89 5C 24 ?? 57 48 83 EC ?? 65 48 8B 04 25 ?? ?? ?? ?? 48 8B D9 8B 15 ?? ?? ?? ?? C6 05");
        }
    }
    namespace ViewModel {
        inline constexpr tks::Memory::Pattern Func_GetViewModelInfo("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 49 8B E8 48 8B F2");
        inline constexpr tks::Memory::Pattern Func_GetIfHandLeftSide("40 53 48 83 EC ?? 80 B9 ?? ?? ?? ?? ?? 48 8B D9 0F 84 ?? ?? ?? ?? 48 8B 89 ?? ?? ?? ?? 48 85 C9 75");
    }
    namespace Flash {
        inline constexpr tks::Memory::Pattern PosCallCmpDrawFlashUpHUD("48 8B F2 48 8B E9 E8 ?? ?? ?? ?? 84 C0 0F 85");
        inline constexpr tks::Memory::Pattern PosCallCmpDrawFlashDownHUD("84 C0 74 4C 8B 85 ?? ?? ?? ?? 49 8D 8F");
        inline constexpr tks::Memory::Pattern PosGetOBOpacity("0F 28 F0 EB 39 48 8B CB E8");
    }
    namespace Spot {
        inline constexpr tks::Memory::Pattern Pos_CallGetPawnMaybeSetAllHUD("48 8B D8 41 BE 80 00 00 00 0F B6 87 ?? ?? ?? ?? 84 C0");
        inline constexpr tks::Memory::Pattern Pos_WriteBombState("41 FF D0 65 48 8B 04 25 ?? ?? ?? ?? 41 8B CF 48 8B 04 C8");// 交叉引用

        inline constexpr tks::Memory::Pattern Pos_SetAllVisible("80 8E ?? ?? ?? ?? 01 EB 26 39 AE ?? ?? ?? ?? 7E 1E");// 从cvar定位
        inline constexpr tks::Memory::Pattern Pos_CmpToSetShow("38 5C 24 ?? 0F 84 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? F3 41 0F 10 8E ?? ?? ?? ?? F3 0F 10 41");// 从cvar定位

        inline constexpr tks::Memory::Pattern Pos_WriteMaybeEnumToChangeRadarPlayerDraw("48 8B 6C 24 ?? 41 39 9E ?? ?? ?? ?? 74 ?? 33 D2");// 交叉引用
        inline constexpr tks::Memory::Pattern Func_FinallyUpdatePlayerState("44 8B F2 41 81 E6 FF FF FF ?? 8B D8 41 33 DE");// 交叉引用

        inline constexpr tks::Memory::Pattern Pos_CmpToSetColor("4C 89 6C 24 ?? 84 DB 0F 84");// 附近引用了 字符串： CCSGO_HudTeamCounter
        inline constexpr tks::Memory::Pattern Pos_CmpToSetTColor("E8 ?? ?? ?? ?? 41 3B C5 0F 85 ?? ?? ?? ?? F6 86");// 附近引用了 字符串： CCSGO_HudTeamCounter
        inline constexpr tks::Memory::Pattern Pos_CmpToSetCTColor("E8 ?? ?? ?? ?? 83 F8 03 75 ?? 8B D3");// 附近引用了 字符串： CCSGO_HudTeamCounter
    }
    // "particles/entity/spectator_utility_trail.vpcf", m_nSnapshotTrajectoryEffectIndex
    namespace Particle {
        inline constexpr tks::Memory::Pattern Func_ParticleManager_Get("48 8B 05 ?? ?? ?? ?? C3 CC CC CC CC CC CC CC CC 48 89 5C 24 10 57");
        inline constexpr tks::Memory::Pattern Func_ParticleManager_CreateParticle("4C 8B DC 53 48 81 EC ?? ?? ?? ?? F2 0F 10 05");
        inline constexpr tks::Memory::Pattern Func_ParticleManager_UpdateParticle("48 89 5C 24 ?? 48 89 74 24 ?? 57 48 83 EC ?? F3 0F 10 1D ?? ?? ?? ?? 41 8B F8 8B DA 4C 8D 05");
        inline constexpr tks::Memory::Pattern Func_ParticleManager_DestroyParticle("83 FA ?? 0F 84 ?? ?? ?? ?? 41 54");
        inline constexpr tks::Memory::Pattern Func_BindTrail("40 56 48 83 EC 20 41 8B F0 49 8B C1");
        inline constexpr tks::Memory::Pattern Pos_PPOG_Load("48 83 BB 40 01 00 00 00 74 0E 33 D2 48 8B CB E8 ?? ?? ?? ?? 84 C0 74 3C 48 8D 05 ?? ?? ?? ?? C7 44 24 30 B2 FD 11 47 4C 8D 8E B0 0B 00 00");
    }
    namespace Sky {
        inline constexpr tks::Memory::Pattern Pos_C_EnvSky_VF10_Call_ForceUpdateSkybox("33 DB 48 8D 05 ?? ?? ?? ?? 48 8B CF 48 89 44 24 ??");
    }
    namespace Sound {
        inline constexpr tks::Memory::Pattern ifShowSpeaker("84 C0 0F 85 ?? ?? 00 00 48 8B 0D ?? ?? ?? ?? 48 8B 01 FF 90 ?? ?? ?? ?? 85 C0");
        inline constexpr tks::Memory::Pattern GetVoiceStatus("48 8B 05 ?? ?? ?? ?? C3 CC CC CC CC CC CC CC CC 48 8D 05");
        inline constexpr tks::Memory::Pattern UpdateSpeakerStatus("48 89 5C 24 08 55 56 57 48 83 EC 30 48 8B 05");

        inline constexpr tks::Memory::Pattern PlayEntitySound("48 89 5C 24 ?? 48 89 6C 24 ?? 48 89 74 24 ?? 57 48 81 EC ?? ?? ?? ?? 49 8B E8");
        inline constexpr tks::Memory::Pattern Pos_CallGetPawnUpdateCirclePos("48 85 C0 0F 84 ?? ?? 00 00 48 89 6C 24 ?? 48 8D 54 24 ?? 48 89 74 24 ?? 48 8B C8");
        inline constexpr tks::Memory::Pattern Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque("48 3B D8 75 39 0F 28 DE");
        inline constexpr tks::Memory::Pattern Pos_CallGetPawnMaybeOtherAsyncSoundEnque("48 3B F8 0F 85 ?? ?? ?? ?? 0F 28 DE 40");

        inline constexpr tks::Memory::Pattern Func_ProcessVoiceBan("48 63 F8 85 F6 75");
        inline constexpr tks::Memory::Pattern Pos_MovSoundOpSystem001("48 8B 0D ?? ?? ?? ?? 48 83 C1 08 48 8B 01 FF 90 88 00 00 00");
        
        inline constexpr tks::Memory::Pattern Pos_OnCMsgSosStartSoundEvent_AcquiredLock("48 8B 47 ?? 48 83 E0 FC F2 0F 11 74 24 50");
        inline constexpr tks::Memory::Pattern Pos_OnCMsgSosStartSoundEvent_Clean("E8 ?? ?? ?? ?? B8 FF FF 00 00 66 01 45 ?? 75 20 C7 45 ?? 00 00 00 00 B8 FD FF FF FF F0 0F C1 45 ?? 83 C0 FD 74 0A 48 8D 4D");
    }
    namespace GSI {
        inline constexpr tks::Memory::Pattern Pos_GSI_ID_ForSpecTarget_call_GetOBingPawn("48 8B F0 48 85 C0 0F 84 ?? ?? 00 00 8B 90 ?? ?? 00 00");
    }
    namespace MapRemap {
        namespace Protobuf {
            inline constexpr tks::Memory::Pattern Pos_DemoFileHeader_PraseString("48 8B D8 48 85 C0 0F 85 1F FF FF FF E9 4A 03 00 00");
            inline constexpr tks::Memory::Pattern Pos_CNETMsg_SpawnGroup_Load_PraseString("48 8B D8 48 85 C0 0F 85 1C FF FF FF E9 58 05 00 00");
            inline constexpr tks::Memory::Pattern Pos_CSVCMsg_ServerInfo_PraseString("48 8B D8 48 85 C0 0F 85 14 FC FF FF E9 16 01 00 00");
            inline constexpr tks::Memory::Pattern Pos_CSVCMsg_ClearAllStringTables_PraseString("48 8B D8 48 85 C0 0F 85 C0 FE FF FF EB 60");
            inline constexpr tks::Memory::Pattern Pos_CSVCMsg_GameSessionConfiguration_PraseString("48 8B D8 48 85 C0 0F 85 ?? ?? ?? ?? E9 ?? ?? ?? ?? 40 80 FF 52 0F 85 ?? ?? ?? ?? 83 4E");
        }
        inline constexpr tks::Memory::Pattern Pos_MapKVReaded("89 5C ?? ?? A9 FF FF FF 7F 76 1C C1 E8 1F 84 C0 75 15 48 8B 05 ?? ?? ?? ?? 48 8B 54 ?? ?? 48 8B 08 48 8B 01 FF 50 ?? 48 85 ED 48 8B 6C");

        inline constexpr tks::Memory::Pattern Pos_Log_Failedloading("8B 0D ?? ?? ?? ?? 4C 8D 0D ?? ?? ?? ?? 41 B8 FF 00 00 FF 48 89 5C ?? ?? BA 03 00 00 00 48 89 44 ?? ?? FF 15");
        inline constexpr tks::Memory::Pattern Pos_Manifest_AddFullPath("FF 15 ?? ?? ?? ?? 0F B7 85 ?? ?? ?? ?? B9 FF FF 00 00 66 3B C1 74 2B 41 8B 16");

        inline constexpr tks::Memory::Pattern Func_RequestResourceByHash("48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 49 8B F8 48 8B DA");
        
    }
    namespace ResourceSystem {
        inline constexpr tks::Memory::Pattern Func_FindResourceByHash("48 89 5C 24 18 48 89 6C 24 20 56 57 41 56 48 83 EC 20");
        inline constexpr tks::Memory::Pattern FixupResourceName("48 89 5C 24 ?? 48 89 6C 24 ?? 56 57 41 56 48 83 EC ?? 8B 41");
    }
    namespace SceneSystem {
        inline constexpr tks::Memory::Pattern Func_DrawSceneData("48 89 5c 24 20 55 48 83 ec 30 f6 81 ?? ?? 00 00 40");
        inline constexpr tks::Memory::Pattern Func_DrawCurrentPrimitives("4c 8b dc 53 48 81 ec d0 00 00 00 83 79 30 01 48 8b d9 0f 8c ?? ?? ?? ?? 48 8b 49 20 48 8d 15");
        inline constexpr tks::Memory::Pattern Func_InitDrawingData("48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 57 41 54 41 55 41 56 41 57 48 81 ec ?? ?? 00 00 0f b6 81 ?? ?? 00 00 48 8b d9 4c 8b fa");
    }
    namespace Demo {
        inline constexpr tks::Memory::Pattern Pos_Call_GetCCSDemoController("E8 ?? ?? ?? ?? 0F 57 DB 45 33 C0 8B D3 48 8B C8");
        inline constexpr tks::Memory::Pattern CCSGO_EndOfMatch_Activate("48 8B C4 88 50 10 55 41 56 48 8B EC");
        inline constexpr tks::Memory::Pattern Pos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd("0F 84 ?? ?? ?? ?? 80 BF ?? ?? ?? ?? 00 C6 87 ?? ?? ?? ?? 01");
    }
    namespace Econ {
        inline constexpr tks::Memory::Pattern RegenerateWeaponSkins("48 83 EC ?? E8 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 10");
        inline constexpr tks::Memory::Pattern Pos_GetResponseSystemManager("48 8B 0D ?? ?? ?? ?? 48 85 C9 74 08 48 8B 01 FF 50 10");

        namespace CCStrike15ItemSystem {
            inline constexpr tks::Memory::Pattern GetInner("48 83 EC 28 48 8B 05 ?? ?? ?? ?? 48 85 C0 0F 85 87 00 00 00");
            inline constexpr tks::Memory::Pattern FindPaintDefByIndex("89 54 24 10 53 48 83 EC 20 48 8B D9 48 8D 54 24 38 48 81 C1 98 02 00 00");
        }
        namespace CSkeletonInstance {
            inline constexpr tks::Memory::Pattern UpdateMeshGroupMask("48 89 5C 24 ?? 48 89 74 24 ?? 57 48 83 EC ?? 48 8D 99 ?? ?? ?? ?? 48 8B 71");
            namespace CModelState {
                inline constexpr tks::Memory::Pattern NetUpdateMeshGroupMask("40 53 48 83 EC 20 4C 8B 02 48 8B D9 4C 39 81 ?? ?? ?? ?? 74 40");
            }
        }
        namespace CEconItemView {
            inline constexpr tks::Memory::Pattern GetPaintKit("48 89 5C 24 08 57 48 83 EC 40 8B 15 ?? ?? ?? ?? 48 8B F9 65 48 8B 04 25 ?? ?? ?? ?? B9 68 00 00 00 48 8B 04 D0 8B 04 01 39 05 ?? ?? ?? ?? 0F 8F 95");
            inline constexpr tks::Memory::Pattern GetEconItemViewFromItemID("40 53 48 83 EC 20 48 8B D9 48 8B 0D ?? ?? ?? ?? 48 85 C9 74 0D 48 8B D3");
            inline constexpr tks::Memory::Pattern GetVData("48 83 EC 28 48 85 C9 74 0A E8");
        }
        namespace CResponseCriteriaSet {
            inline constexpr tks::Memory::Pattern Ctor("48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8D 05 ?? ?? ?? ?? 33 F6 48 89 01 48 8B F9 89 71 08 33 D2");
            inline constexpr tks::Memory::Pattern Dtor("48 89 5C 24 10 57 48 83 EC 20 48 8B F9 33 DB 48 63 49 24");
            inline constexpr tks::Memory::Pattern SetStr("48 89 5C 24 08 57 48 83 EC 50 49 8B D8 0F");
        }
        namespace CResponseQueryResult {
            inline constexpr tks::Memory::Pattern Ctor("48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 33 F6 48 8D 99");
            inline constexpr tks::Memory::Pattern Dtor("48 89 5C 24 08 57 48 83 EC 20 48 8B 91 ?? ?? ?? ?? 33 FF 48 8B D9 48 85 D2 74 17 48 8B 05");
        }
        namespace CSInventoryManager {
            inline constexpr tks::Memory::Pattern Pos_Call_Get("E8 ?? ?? ?? ?? 0F B7 53 10 45 33 C9");
            inline constexpr tks::Memory::Pattern FindEconItemViewByDefinitionIndex("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 41 0F B6 D9");
        }
    }
}
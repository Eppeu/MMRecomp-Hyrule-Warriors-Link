#include "modding.h"
#include "global.h"
#include "recompconfig.h"
#include "recomputils.h"
#include "rt64_extended_gbi.h"
#include "libc64/math64.h"
#include "z64save.h"
#include "overlays/kaleido_scope/ovl_kaleido_scope/z_kaleido_scope.h"

RECOMP_IMPORT("ProxyMM_ObjDepLoader", bool ObjDepLoader_Load(PlayState* play, u8 segment, s16 objectId));
RECOMP_IMPORT("ProxyMM_ObjDepLoader", void ObjDepLoader_Unload(PlayState* play, u8 segment, s16 objectId));

/* Object segment
*1 - billboard matrix
*2 - scene
*3 - room
*4 - gameplay keep
*5 - field/dungeon keep
*6 - actors
*7- hilite
*8/9/10/11/12/13 - free slots used by actors for various purposes 
*14 - z buffer
*15 - frame buffer
*/

typedef enum
{
    Keaton_FD_Link,
    Keaton_Only_Link,
    FD_Only_Link,
    None_Link,
} LinkMaskType;

typedef enum
{
    Keaton_FD_DekuLink,
    Keaton_Only_DekuLink,
    FD_Only_DekuLink,
    None_DekuLink,
} DekuLinkMaskType;

typedef enum
{
    Keaton_FD_GoronLink,
    Keaton_Only_GoronLink,
    FD_Only_GoronLink,
    None_GoronLink,
} GoronLinkMaskType;

typedef enum
{
    Keaton_FD_ZoraLink,
    Keaton_Only_ZoraLink,
    FD_Only_ZoraLink,
    None_ZoraLink,
} ZoraLinkMaskType;

typedef enum
{
    Keaton_Only_FDLink,
    None_FDLink,
} FDLinkMaskType;


#define LINK_MASK_TYPE ((LinkMaskType)recomp_get_config_u32("link_mask_option"))
#define DEKU_LINK_MASK_TYPE ((DekuLinkMaskType)recomp_get_config_u32("deku_mask_option"))
#define GORON_LINK_MASK_TYPE ((GoronLinkMaskType)recomp_get_config_u32("goron_mask_option"))
#define ZORA_LINK_MASK_TYPE ((ZoraLinkMaskType)recomp_get_config_u32("zora_mask_option"))
#define FD_LINK_MASK_TYPE ((FDLinkMaskType)recomp_get_config_u32("fierce_deity_mask_option"))

extern Gfx* D_801C0B20[];

void DrawMask_YS_ZS(Gfx** pkt, PlayState* play, float x, float y, float z, float scale_x, float scale_y, float scale_z, s16 rot_ys, s16 rot_zs,ObjectId MaskID, PlayerMask MaskList)
{
    Matrix_Push(); 
    Matrix_Translate(x, y, z, MTXMODE_APPLY);
    Matrix_Scale(scale_x, scale_y, scale_z, MTXMODE_APPLY);
    Matrix_RotateYS(rot_ys, MTXMODE_APPLY);
    Matrix_RotateZS(rot_zs, MTXMODE_APPLY);
    gSPMatrix((*pkt)++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    
    ObjDepLoader_Load(play, 0x0A, MaskID);
    gSPDisplayList((*pkt)++,(Gfx*)D_801C0B20[MaskList - 1]);
    ObjDepLoader_Unload(play, 0x0A, MaskID);

    Matrix_Pop();
}

void DrawMask_XS_YS_ZS(Gfx** pkt, PlayState* play, float x, float y, float z, float scale_x, float scale_y, float scale_z, s16 rot_xs,s16 rot_ys, s16 rot_zs,ObjectId MaskID, PlayerMask MaskList)
{
    Matrix_Push(); 
    Matrix_Translate(x, y, z, MTXMODE_APPLY);
    Matrix_Scale(scale_x, scale_y, scale_z, MTXMODE_APPLY);
    Matrix_RotateXS(rot_xs, MTXMODE_APPLY);
    Matrix_RotateYS(rot_ys, MTXMODE_APPLY);
    Matrix_RotateZS(rot_zs, MTXMODE_APPLY);
    gSPMatrix((*pkt)++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    
    ObjDepLoader_Load(play, 0x0A, MaskID);
    gSPDisplayList((*pkt)++,(Gfx*)D_801C0B20[MaskList - 1]);
    ObjDepLoader_Unload(play, 0x0A, MaskID);

    Matrix_Pop();
}

void DrawMask_SPECIAL_ZORA_KEATON(Gfx** pkt, PlayState* play, float x, float y, float z, float scale_x, float scale_y, float scale_z, s16 rot_ys, s16 rot_zs, s16 rot_xs, ObjectId MaskID, PlayerMask MaskList)
{
    Matrix_Push(); 
    Matrix_Translate(x, y, z, MTXMODE_APPLY);
    Matrix_Scale(scale_x, scale_y, scale_z, MTXMODE_APPLY);
    Matrix_RotateYS(rot_ys, MTXMODE_APPLY);
    Matrix_RotateZS(rot_zs, MTXMODE_APPLY);
    Matrix_RotateXS(rot_xs, MTXMODE_APPLY);
    gSPMatrix((*pkt)++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    
    ObjDepLoader_Load(play, 0x0A, MaskID);
    gSPDisplayList((*pkt)++,(Gfx*)D_801C0B20[MaskList - 1]);
    ObjDepLoader_Unload(play, 0x0A, MaskID);

    Matrix_Pop();
}

RECOMP_HOOK("Player_PostLimbDrawGameplay")
void KeatonMaskOnLink(PlayState* play, s32 limbIndex, Gfx** dList1, Gfx** dList2, Vec3s* rot, Actor* actor)
{
    Player* player = GET_PLAYER(play);
    if (limbIndex == PLAYER_LIMB_HEAD) // Keaton Mask
    {
    OPEN_DISPS(play->state.gfxCtx); 
        if (INV_CONTENT(ITEM_MASK_KEATON) == ITEM_MASK_KEATON && player->transformation == PLAYER_FORM_HUMAN && player->currentMask == PLAYER_MASK_NONE | player->currentMask == PLAYER_MASK_DEKU
        | player->currentMask == PLAYER_MASK_GORON | player->currentMask == PLAYER_MASK_ZORA | player->currentMask == PLAYER_MASK_FIERCE_DEITY)
        {
            if (LINK_MASK_TYPE == Keaton_FD_Link || LINK_MASK_TYPE == Keaton_Only_Link)
            {
                DrawMask_YS_ZS(&POLY_OPA_DISP, play, 300.0f, -250.0f, -58.0f, 0.7f, 0.7f, 0.7f, 16000, -3000,OBJECT_MASK_KI_TAN, PLAYER_MASK_KEATON);
            }
            else if (LINK_MASK_TYPE == FD_Only_Link || LINK_MASK_TYPE == None_Link)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_KEATON) == ITEM_MASK_KEATON && player->transformation == PLAYER_FORM_DEKU)
        {
            if (DEKU_LINK_MASK_TYPE == Keaton_FD_DekuLink || DEKU_LINK_MASK_TYPE == Keaton_Only_DekuLink)
            {
                DrawMask_YS_ZS(&POLY_OPA_DISP, play, -250.0f, -550.0f, -275.0f, 0.9f, 0.9f, 0.9f, 16000, -3000,OBJECT_MASK_KI_TAN, PLAYER_MASK_KEATON);
            }
            else if (DEKU_LINK_MASK_TYPE == FD_Only_DekuLink || DEKU_LINK_MASK_TYPE == None_DekuLink)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_KEATON) == ITEM_MASK_KEATON && player->transformation == PLAYER_FORM_GORON)
        {
            if (GORON_LINK_MASK_TYPE == Keaton_FD_GoronLink || GORON_LINK_MASK_TYPE == Keaton_Only_GoronLink)
            {
                DrawMask_YS_ZS(&POLY_OPA_DISP, play, -1000.0f, -600.0f, -100.0f, 1.25f, 1.25f, 1.25f, 16000, -3000,OBJECT_MASK_KI_TAN, PLAYER_MASK_KEATON);
            }
            else if (GORON_LINK_MASK_TYPE == FD_Only_GoronLink || GORON_LINK_MASK_TYPE == None_GoronLink)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_KEATON) == ITEM_MASK_KEATON && player->transformation == PLAYER_FORM_ZORA)
        {
            if (ZORA_LINK_MASK_TYPE == Keaton_FD_ZoraLink || ZORA_LINK_MASK_TYPE == Keaton_Only_ZoraLink)
            {
                DrawMask_SPECIAL_ZORA_KEATON(&POLY_OPA_DISP, play, -230.0f, -400.0f, -10.0f, 0.6f, 0.6f, 0.6f, 16000, 0, -7000, OBJECT_MASK_KI_TAN, PLAYER_MASK_KEATON);
            }
            else if (ZORA_LINK_MASK_TYPE == FD_Only_ZoraLink || ZORA_LINK_MASK_TYPE == None_ZoraLink)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_KEATON) == ITEM_MASK_KEATON && player->transformation == PLAYER_FORM_FIERCE_DEITY)
        {
            if (FD_LINK_MASK_TYPE == Keaton_Only_FDLink)
            {
                DrawMask_YS_ZS(&POLY_OPA_DISP, play, -100.0f, -400.0f, -10.0f,0.6f, 0.6f, 0.6f, 16000, 0,OBJECT_MASK_KI_TAN, PLAYER_MASK_KEATON);
            }
            else if (FD_LINK_MASK_TYPE == None_FDLink)
            {
                return;
            }
        }
    }
    CLOSE_DISPS(play->state.gfxCtx);
    
    if (limbIndex == PLAYER_LIMB_WAIST) // Fierce Deity Mask
    {
    OPEN_DISPS(play->state.gfxCtx);
        if (INV_CONTENT(ITEM_MASK_FIERCE_DEITY) == ITEM_MASK_FIERCE_DEITY && player->transformation == PLAYER_FORM_HUMAN)
        {
            if (LINK_MASK_TYPE == Keaton_FD_Link || LINK_MASK_TYPE == FD_Only_Link)
            {
                DrawMask_XS_YS_ZS(&POLY_OPA_DISP, play, 650.0f, -100.0f, 80.0f, 0.650f, 0.650f, 0.650f, 10000, 30000, 15000, OBJECT_MASK_BOY, PLAYER_MASK_FIERCE_DEITY);
            }
            else if (LINK_MASK_TYPE == Keaton_Only_Link|| LINK_MASK_TYPE == None_Link)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_FIERCE_DEITY) == ITEM_MASK_FIERCE_DEITY && player->transformation == PLAYER_FORM_DEKU)
        {
            if (DEKU_LINK_MASK_TYPE == Keaton_FD_DekuLink || DEKU_LINK_MASK_TYPE == FD_Only_DekuLink)
            {
                DrawMask_XS_YS_ZS(&POLY_OPA_DISP, play, 500.0f, -100.0f, 80.0f, 0.5f, 0.5f, 0.5f, 10000, 30000, 15000, OBJECT_MASK_BOY, PLAYER_MASK_FIERCE_DEITY);
            }
            else if (DEKU_LINK_MASK_TYPE == Keaton_Only_DekuLink|| DEKU_LINK_MASK_TYPE == None_DekuLink)
            {
                return;
            }
        }
        if (INV_CONTENT(ITEM_MASK_FIERCE_DEITY) == ITEM_MASK_FIERCE_DEITY && player->transformation == PLAYER_FORM_ZORA)
        {
            if (ZORA_LINK_MASK_TYPE == Keaton_FD_ZoraLink || ZORA_LINK_MASK_TYPE == FD_Only_ZoraLink)
            {
                DrawMask_XS_YS_ZS(&POLY_OPA_DISP, play, 700.0f, -100.0f, 0.0f, 0.750f, 0.750f, 0.750f, 6000, 30000, 15000, OBJECT_MASK_BOY, PLAYER_MASK_FIERCE_DEITY);
            }
            else if (ZORA_LINK_MASK_TYPE == Keaton_Only_ZoraLink|| ZORA_LINK_MASK_TYPE == None_ZoraLink)
            {
                return;
            }
        }
    CLOSE_DISPS(play->state.gfxCtx);
    }
    
    if (limbIndex == PLAYER_LIMB_COLLAR) // Goron Mask / FD Mask on Necklace
    {
        OPEN_DISPS(play->state.gfxCtx);
        if (INV_CONTENT(ITEM_MASK_FIERCE_DEITY) == ITEM_MASK_FIERCE_DEITY && player->transformation == PLAYER_FORM_GORON)
        {
            if (GORON_LINK_MASK_TYPE == Keaton_FD_GoronLink || GORON_LINK_MASK_TYPE == FD_Only_GoronLink)
            {
                DrawMask_YS_ZS(&POLY_OPA_DISP, play, 1600.0f, 1100.0f, 80.0f, 0.9f, 0.9f, 0.9f, 0, 10000, OBJECT_MASK_BOY, PLAYER_MASK_FIERCE_DEITY);
            }
            else if (GORON_LINK_MASK_TYPE == Keaton_Only_GoronLink|| GORON_LINK_MASK_TYPE == None_GoronLink)
            {
                return;
            }
        }
        CLOSE_DISPS(play->state.gfxCtx);
    }
}

#ifndef TOOIE_PRE_BACKGROUND_H
#define TOOIE_PRE_BACKGROUND_H
#include "camera_internal_02.h"
_Static_assert(!(TOOIE_CAMERA_PRE_WORLD&0x80000000u),"saved PRE role top bit must be clear");
/* Public tuples: SIMPLE/PROJECTION/NOPUSH/LINEAR and SIMPLE/MODELVIEW/PUSH/AUTO-order.
 * Both interpolate position/rotation; scale/skew/perspective and tile/lookat use AUTO;
 * vertex/texcoord use SKIP, edit NONE and aspect AUTO. */
#define CAM_POLICY_PRE_SIMPLE 0x0201152Au
#define CAM_POLICY_PRE_MODEL 0x02031529u
#define CAM_NEAR_WORD 0xECu /* original CA6C0/E3C8C camera lens words */
#define CAM_FAR_WORD 0xF0u
#define PRE_HEADER_FLAGS 0xAu
#define PRE_HEADER_BONES 0x18u
#define PRE_HEADER_DEFORM 0x28u
extern volatile u32 D_80127658,D_80128780[2];
struct TooiePreView { u32 birth,revision,scale,far_word,id,epoch; };
struct TooiePrePending { u32 graphics,begin,epoch,base,depth,mask,group; };
struct TooiePreBackground { struct TooiePreView view[4]; struct TooiePrePending pending; };
extern struct TooiePreBackground tooie_pre_background;
_Static_assert(sizeof(struct TooiePreBackground)==124,"96 PRE keys plus28 admitted scope");
CAM_INLINE u32 cam_pre_model_valid(u32 model) {
    u16 flags;
    u32 bones;
    u32 deform;

    if(model<0x80000000u)
        return 0;
    if(model>0x80FFFFD7u)
        return 0;
    if(model&3u)
        return 0;

    flags=*(volatile u16*)(model+PRE_HEADER_FLAGS);
    if(flags&0x40u)
        return 0;

    bones=*(volatile u32*)(model+PRE_HEADER_BONES);
    if(bones)
        return 0;

    deform=*(volatile u32*)(model+PRE_HEADER_DEFORM);
    if(deform)
        return 0;

    return 1;
}
CAM_INLINE u32 cam_pre_admit(u32 graphics,u32 cursor) {
    struct TooieCameraControl* control=&CAM_STATE.control;
    struct TooiePrePending* pending=&tooie_pre_background.pending;
    u32 slot;
    u32 model;
    u32 mask=0;
    u32 cost=0;
    u32 enable;

    if(graphics!=(u32)&D_80127658 || !control->active || control->latch || control->main_reserve ||
       D_8012D508 || pending->depth)
        return 0;
    if(pending->epoch==control->epoch && pending->mask)
        return 0;                   /* this epoch's committed slots are not yet consumed */

    /* Slots are read once each, in order; a present but invalid model refuses before the next slot is read. */
    for(slot=0;slot<2u;slot++){
        model=D_80128780[slot];
        if(!model)
            continue;
        if(!cam_pre_model_valid(model))
            return 0;
        mask|=1u<<slot;
        cost+=24u;
    }
    if(!(mask&1u))
        return 0;                   /* the first slot gates admission */
    enable=control->main_extra?0u:8u;

    /* Enable, projection, two original DA words and the IGNORE margin must fit; nothing is charged here.
     * Only budget refusals are counted. */
    if((cursor&7u) ||
       cursor<control->main_base ||
       cursor<control->main_begin ||
       cursor>control->main_end-(cost+enable+48u) ||
       control->main_extra>TOOIE_CAMERA_EXTRA_BYTES-(cost+enable+32u)){
        return 0;
    }
    return mask;
}
CAM_INLINE u32 cam_pre_production_id(u32 camera,u32 view,u32 scale,u32 mask) {
    struct TooieCameraControl* control=&CAM_STATE.control;
    struct TooieCameraRecord* record;
    struct TooiePreView* entry;
    u32 previous;
    u32 far_word;
    u32 id;

    if(!control->active || control->latch || view>=4u || !control->epoch || control->epoch==0xFFFFFFFFu)
        return 0;                   /* nothing touched */

    /* One decision per view per epoch: the epoch is claimed before any further test. */
    entry=&tooie_pre_background.view[view];
    previous=entry->epoch;
    if(previous==control->epoch)
        return 0;
    entry->epoch=control->epoch;

    /* Ineligible this epoch: drop the id. cam_find is not called when mask is 0. */
    if(!mask){
        entry->id=0;
        return 0;
    }
    record=cam_find(camera);
    if(!record || (scale&0x7FFFFFFFu)==0 || (scale&0x7F800000u)==0x7F800000u){
        entry->id=0;
        return 0;
    }
    /* Near must be the exact 5.0f word; only then is far read. */
    if(*(volatile u32*)(camera+CAM_NEAR_WORD)!=0x40A00000u){
        entry->id=0;
        return 0;
    }
    far_word=*(volatile u32*)(camera+CAM_FAR_WORD);
    if(far_word<=0x40A00000u || far_word>=0x7F800000u){
        entry->id=0;
        return 0;
    }

    /* Reuse only on the consecutive epoch with an identical key, compared in key order. */
    id=entry->id;
    if(id &&
       previous+1u==control->epoch &&
       entry->birth==record->birth &&
       entry->revision==record->revision &&
       entry->scale==scale &&
       entry->far_word==far_word)
        return id;

    /* Allocate three consecutive ids: id, id+1u, id+2u (begin uses id+1u+slot). */
    id=control->next_id;
    if(id<TOOIE_CAMERA_ID_FIRST || id>TOOIE_CAMERA_ID_END-3u){
        entry->id=0;
        return 0;
    }
    control->next_id=id+3u;
    entry->id=id;
    entry->birth=record->birth;
    entry->revision=record->revision;
    entry->scale=scale;
    entry->far_word=far_word;
    return id;
}
CAM_INLINE void cam_pre_commit(u32 before,u32 after,u32 mask,u32 id) {
    struct TooieCameraControl* control=&CAM_STATE.control;
    struct TooiePrePending* pending=&tooie_pre_background.pending;
    u32 group;
    u32 cost;

    if(!id || !mask){
        return;
    }
    group=after-16u;
    cost=((mask&1u)!=0u)*24u+((mask&2u)!=0u)*24u;

    /* State, then producer output: the 16-byte group, or 24 bytes with a first Enable. */
    if(control->latch ||
       D_8012D508 ||
       (after!=before+16u && after!=before+24u)){
        control->latch=1;
        return;
    }
    /* Group range before its four words are read. */
    if((group&7u) ||
       group<control->main_base ||
       group>control->main_end-16u ||
       *(volatile u32*)group!=CAM_GROUP_OPCODE ||
       *(volatile u32*)(group+4u)!=id ||
       *(volatile u32*)(group+8u)!=CAM_POLICY_PRE_SIMPLE ||
       *(volatile u32*)(group+12u)){
        control->latch=1;
        return;
    }
    /* Room for the admitted slot scopes. */
    if(after>control->main_end-(cost+32u) ||
       control->main_extra>TOOIE_CAMERA_EXTRA_BYTES-(cost+16u)){
        control->latch=1;
        return;
    }

    /* Prepay the scopes, then publish the admission. */
    control->main_extra+=cost;
    pending->epoch=control->epoch;
    pending->base=control->main_base;
    pending->mask=mask;
    pending->group=group;
}
#endif

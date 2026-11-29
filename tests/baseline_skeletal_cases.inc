// Included inside the existing draw fixture's anonymous namespace after PaletteFixture.
// All model/pose bytes below are synthetic scalar witnesses, never copied game assets.
#ifndef TOOIE_SKELETAL_MAX_FRAME_BYTES
#error Supply the measured maximum nested guest frame extent for these extractions
#endif
static_assert(TOOIE_SKELETAL_MAX_FRAME_BYTES<guard,"skeletal fixture stack guard");
static_assert(sizeof(TooieNpc665Slot)==72 && offsetof(TooieNpc665Slot,skeletal_limits)==60,
    "named skeletal word preserves the resident slot ABI");
constexpr uint32_t skeletal_route=0x80000004u,npc_route=0x80000003u;
constexpr uint32_t npc_idle=0x66500000u,npc_active=2u,npc_failed=4u;
// L06c-2: NPC665 stays selected while the BK image links no sidecar; every group reading it is B4.
static_assert(TOOIE_NPC665_SELECTED==1u,"L06c-2: selection kept with the BK section absent");
#ifndef TOOIE_BK_B4_FIXTURE
#error NPC665 skeletal groups need the linked NPC665 sidecar
#endif
struct SkeletalRow { uint32_t resource,graph,lists,vertices,attributes,bytes,poses,bones,hybrids; };
// Rows 4..8 mirror the guest census rows (execution-facts01), rows 9..14 the WP7 shared ordinary
// rows (execution-facts21/25): header tuple, extent, poses and executed DCF48/type24 bounds. Model
// bytes stay synthetic scalars.
constexpr std::array<SkeletalRow,14> skeletal_rows={{{0x707,41408,6304,21024,16392,43280,23,23,18},
    {0x671,16536,760,6832,6600,17656,14,14,13},
    {0x90C,41672,6352,21488,16824,43560,23,23,18},
    {0x616,4616,192,1712,1592,5016,7,7,4},
    {0x617,6032,912,3248,3160,6272,5,5,2},
    {0x627,784,384,616,592,836,1,1,0},
    {0x651,6040,2176,4128,4008,6292,7,7,0},
    {0x656,5152,2176,4296,4208,5340,5,5,0},
    {0x92A,9432,4264,7024,6840,9804,11,11,0},
    {0x676,13528,760,5064,4784,14424,17,17,6},
    {0x88F,22752,4864,10104,9792,23512,19,19,0},
    {0x7F8,24256,4192,9432,9296,24544,8,8,0},
    {0x801,21696,14128,17392,17336,21888,3,3,0},
    {0x915,15064,5032,7936,7880,15336,3,3,2}}};
struct SkeletalFixture {
    PaletteFixture f;
    SkeletalRow row;
    uint32_t effective_model=palette_model;
    explicit SkeletalFixture(SkeletalRow value=skeletal_rows[0]):row(value) {
        auto* rdram=f.rdram; // MEM_H expands against this conventional fixture name.
        player_case=0;skeletal_view=skeletal_phase=0;
        for(uint32_t index=0;index<row.poses;++index)
            for(uint32_t diagonal=0;diagonal<4;++diagonal)
                put(f.rdram,palette_pose+0x50+index*64+diagonal*20,0x3F800000);
        MEM_H(0x10,guest(palette_descriptor))=1;
        prepare(1);
    }
    ~SkeletalFixture(){player_case=-1;skeletal_view=skeletal_phase=0;skeletal_boundary=-1;}
    uint32_t rec() const {return f.record();}
    uint32_t field(size_t offset) const {return f.field(offset);}
    uint32_t slot(size_t offset) const {return word(f.rdram,rec()+uint32_t(offset));}
    uint32_t packed() const {return row.poses|(row.bones<<8)|(row.hybrids<<16);}
    uint32_t paid() const {return 32+24*row.bones+32*row.hybrids;}
    void camera(uint32_t epoch,uint32_t id=0xA0000001) {
        auto* r=f.rdram;
        constexpr uint32_t cs=TOOIE_CAMERA_STATE_VRAM;
        constexpr uint32_t cc=cs+offsetof(TooieCameraState,control),cp=cs+offsetof(TooieCameraState,saved);
        put(r,cc+offsetof(TooieCameraControl,epoch),epoch);
        put(r,cc+offsetof(TooieCameraControl,main_begin),player_pool);
        put(r,cc+offsetof(TooieCameraControl,main_end),player_pool+TOOIE_CAMERA_M_BYTES);
        put(r,cs+offsetof(TooieCameraRecord,pointer),0x803A0000);
        put(r,cs+offsetof(TooieCameraRecord,birth),1);
        put(r,cs+offsetof(TooieCameraRecord,valid),1);
        put(r,cs+offsetof(TooieCameraRecord,view_id)+skeletal_view*4,id);
        put(r,cs+offsetof(TooieCameraRecord,view_scale)+skeletal_view*4,0x3F800000);
        put(r,cp+offsetof(TooieCameraProduction,matrix),0x803A1000);
        put(r,cp+offsetof(TooieCameraProduction,camera),0x803A0000);
        put(r,cp+offsetof(TooieCameraProduction,birth),1);
        put(r,cp+offsetof(TooieCameraProduction,view),skeletal_view);
        put(r,cp+offsetof(TooieCameraProduction,scale),0x3F800000);
        put(r,cp+offsetof(TooieCameraProduction,id),id);
        put(r,cp+offsetof(TooieCameraProduction,role),TOOIE_CAMERA_WORLD_INITIAL);
        put(r,cp+offsetof(TooieCameraProduction,epoch),epoch);
        put(r,cp+offsetof(TooieCameraProduction,valid),1);
        put(r,cp+offsetof(TooieCameraProduction,policy),0x02008AAA);
        put(r,0x8012D500,0x803A0000);put(r,0x8012D558,0x803A1000);
        put(r,0x80127674,skeletal_view);
    }
    void prepare(uint32_t epoch,uint32_t view=0,uint32_t phase=0,uint32_t camera_id=0xA0000001) {
        skeletal_view=view;skeletal_phase=phase;f.prepare(epoch,0,view,phase);
        auto* r=f.rdram;auto* rdram=r;
        MEM_H(0x14,guest(palette_descriptor))=row.resource;
        put(r,ac+offsetof(TooieActorPaletteContext,pair),(row.resource<<16)|0x1234);
        put(r,effective_model+4,row.graph);MEM_H(8,guest(effective_model))=0x30;
        MEM_H(10,guest(effective_model))=0x10;
        put(r,effective_model+12,row.lists);put(r,effective_model+16,row.vertices);
        put(r,effective_model+0x18,row.attributes);put(r,effective_model+0x28,0);
        if(row.attributes)MEM_H(4,guest(effective_model+row.attributes))=row.poses;
        put(r,palette_pose,row.poses);put(r,palette_pose+4,row.poses);
        put(r,0x8012C95C,effective_model+0x30);put(r,0x8012C960,effective_model+row.lists);
        put(r,0x8012C964,effective_model+row.vertices);
        for(auto entry:std::array<std::array<uint32_t,2>,6>{{{2,0x800DCF48},{3,0x800DD024},
                {10,0x800DD410},{12,0x800DD56C},{17,0x800DD65C},{24,0x800DD998}}})
            put(r,player_dispatch+entry[0]*4,entry[1]);
        camera(epoch,camera_id);
    }
    uint32_t invoke(recomp_func_t* fn,uint32_t a0,uint32_t a1=0,uint32_t a2=0,uint32_t a3=0) {
        auto* r=f.rdram;
        for(uint32_t at=stack-guard;at<stack+32;++at)put_byte(r,at,0xA5);
        auto c=context();c.r4=guest(a0);c.r5=guest(a1);c.r6=guest(a2);c.r7=guest(a3);
        const auto before=c;fn(r,&c);saved(c,before);
        for(uint32_t at=stack-guard;at<stack-TOOIE_SKELETAL_MAX_FRAME_BYTES;++at)
            require(byte(r,at)==0xA5,"skeletal helper stays inside measured nested frames");
        for(uint32_t at=stack+16;at<stack+32;++at)
            require(byte(r,at)==0xA5,"skeletal helper preserves above o32 argument homes");
        return low(c.r2);
    }
    uint32_t begin(){return invoke(candidate::tooie_npc665_admit,player_buffers,palette_cursor_slot,effective_model);}
    void group(uint32_t at,uint32_t id) {
        require(word(f.rdram,at)==0x6400000C && word(f.rdram,at+4)==id &&
            word(f.rdram,at+8)==0x02010AA9 && !word(f.rdram,at+12),"exact shared public skeletal group");
    }
    void admitted(uint32_t expected_limits=0) {
        require(begin()==1,"witness admits through the existing NPC665 export");
        const uint32_t id=word(f.rdram,ac+offsetof(TooieActorPaletteContext,idbase));
        require(word(f.rdram,f.cursor)==0xE0525464 && word(f.rdram,f.cursor+4)==0x10000064,
            "exact public enable precedes root");
        group(f.cursor+8,id+129);
        require(word(f.rdram,palette_cursor_slot)==f.cursor+24,"root reserves exactly 24 bytes");
        require(word(f.rdram,ac+offsetof(TooieActorPaletteContext,admitted))==5 && field(offsetof(TooieRenderBridgeState,active))==1,
            "skeletal owns the shared paid occurrence");
        require(slot(offsetof(TooieNpc665Slot,skeletal_limits))==(expected_limits?expected_limits:packed()),"named per-slot limits");
        put(f.rdram,player_buffers,word(f.rdram,palette_cursor_slot));
    }
    void visit(uint32_t index,bool hybrid) {
        auto* r=f.rdram;uint32_t at=word(r,player_buffers);
        const uint32_t id=word(r,ac+offsetof(TooieActorPaletteContext,idbase));
        uint32_t token=invoke(candidate::tooie_npc665_bone_push,player_buffers,index);
        require(token==1,"top-level bone saves INVALID role");group(at,id+index+1);
        if(hybrid){
            at=word(r,player_buffers);
            require(invoke(candidate::tooie_npc665_leaf_begin,player_buffers)==1,"single-list hybrid admits");
            group(at,id+256+index+1);
            require(word(r,at+16)==0xDA380003 && word(r,at+20)==palette_mtx_pool,
                "hybrid emits original-source LOAD NOPUSH after its group");
            const uint32_t tail=word(r,player_buffers);
            // Explicit original DA reload stand-in. The compiled leaf end must follow it.
            put(r,tail,0xDA380003);put(r,tail+4,palette_mtx_pool+64);put(r,player_buffers,tail+8);
            invoke(candidate::tooie_npc665_leaf_end,player_buffers);
            require(word(r,tail)==0xDA380003 && word(r,tail+8)==0x6400000D && word(r,tail+12)==1,
                "hybrid pop follows and preserves supplied original reload");
        }
        at=word(r,player_buffers);invoke(candidate::tooie_npc665_bone_pop,player_buffers,token);
        require(word(r,at)==0x6400000D && word(r,at+4)==1,"bone pop balances its exact group");
    }
    void refused(uint32_t reason,bool silent=false) {
        std::array<uint32_t,18> before{};
        for(uint32_t i=0;i<before.size();++i)before[i]=word(f.rdram,rec()+i*4);
        const uint32_t blocks=field(offsetof(TooieRenderBridgeState,next_block));
        const uint32_t calls=field(offsetof(TooieRenderBridgeState,silo_calls));
        const uint32_t refusals=field(offsetof(TooieRenderBridgeState,silo_refusals));
        const uint32_t cursor=word(f.rdram,palette_cursor_slot),gfx=word(f.rdram,player_buffers);
        for(uint32_t at=cursor;at<cursor+32;at+=4)put(f.rdram,at,0xA55A1234);
        require(begin()==0,"unsupported or unpaid skeletal draw refuses");
        require(field(offsetof(TooieRenderBridgeState,next_block))==blocks &&
            word(f.rdram,palette_cursor_slot)==cursor && word(f.rdram,player_buffers)==gfx,"refusal pays no IDs or cursors");
        for(uint32_t i=0;i<before.size();++i)require(word(f.rdram,rec()+i*4)==before[i],"precommit refusal preserves every slot word");
        for(uint32_t at=cursor;at<cursor+32;at+=4)require(word(f.rdram,at)==0xA55A1234,"refusal emits no commands");
        require(field(offsetof(TooieRenderBridgeState,silo_calls))==calls+(silent?0:1) &&
            field(offsetof(TooieRenderBridgeState,silo_refusals))==refusals+(silent?0:1),"silent class exclusion versus counted refusal");
        if(!silent)require(field(offsetof(TooieRenderBridgeState,silo_last_reason))==reason,"exact refusal reason");
    }
};

// Title53 uses the actual CPU-root and DE448 bodies. All original tail bytes and
// getter results remain explicit doubles; no original callback or RT64 is executed.
constexpr uint32_t title_private=0x802B1000u;
void title53_suffix(uint8_t* rdram,uint32_t at) {
    for(uint32_t offset=0;offset<184;offset+=4)put(rdram,at+offset,0x13572468);
    put(rdram,at,0xDA380002);put(rdram,at+4,palette_mtx_pool); // Original header0 root load.
    for(uint32_t i=0;i<15;++i) {
        put(rdram,at+8+i*8,0xDE000000);put(rdram,at+12+i*8,palette_model+424+i*8);
    }
    put(rdram,at+128,0xD8380002);put(rdram,at+132,64); // Original modelview pop.
    // The remaining48 bytes stand for the conservative scalar remainder allowance.
    put(rdram,player_buffers,at+184);
    put(rdram,player_buffers+4,word(rdram,player_buffers+4)+64);
    for(uint32_t address:{0x8012C9A8u,0x8012C968u,0x8012C960u,0x8012CA18u})put(rdram,address,0);
}
struct Title53Fixture {
    SkeletalFixture t{SkeletalRow{0x65E,14712,424,4096,6936,14952,19,0,0}};
    Title53Fixture(){title_private_result=title_private;title_private_getters=0;prepare(1);}
    ~Title53Fixture(){title_boundary=false;}
    void prepare(uint32_t epoch,uint32_t view=0,uint32_t phase=0) {
        t.prepare(epoch,view,phase);
        auto* rdram=t.f.rdram;
        MEM_H(0x16,guest(palette_descriptor))=0;
        put(rdram,ac+12,0x065E0000);put(rdram,0x8012CA18,0x65E);
        put(rdram,palette_actor+0x74,0x10000000);MEM_H(0x76,guest(palette_actor))=0x53u<<7;
        MEM_H(0x86,guest(palette_actor))=1;
        put(rdram,palette_data,0x00040317);put(rdram,palette_data+0x40,0x80803D0C);
        MEM_H(0xC6,guest(title_private))=0;
        MEM_H(10,guest(t.effective_model))=0;put(rdram,t.effective_model+0x28,3024);
        put(rdram,player_dispatch+17*4,0x800DD65C);
    }
    uint32_t begin(uint32_t camera=0xA0000001) {
        return t.invoke(candidate::tooie_actor_cpu_root_begin,player_buffers,palette_cursor_slot,t.effective_model,camera);
    }
    uint32_t admitted(uint32_t admitted=TOOIE_BRIDGE_TITLE53_ADMITTED) {
        const uint32_t root=begin();auto* r=t.f.rdram;
        require(root && word(r,palette_cursor_slot)==t.f.cursor+24,"title CPU root reserves one public push");
        const std::array<uint32_t,6> expected={0xE0525464,0x10000064,0x6400000C,root+1,0x02014AA9,0};
        for(uint32_t i=0;i<expected.size();++i)require(word(r,t.f.cursor+i*4)==expected[i],"exact CPU vertex-AUTO public group");
        require(word(r,ac+48)==admitted && t.field(offsetof(TooieRenderBridgeState,extra_bytes))==32,
            "title and ordinary CPU routes retain exact32-byte debit");
        return root;
    }
    void finish(bool tripwire=false) {
        auto* r=t.f.rdram;
        const uint32_t at=word(r,palette_cursor_slot);
        title53_suffix(r,at);
        if(tripwire)put(r,state+offsetof(TooieRenderBridgeState,births),2);
        t.invoke(candidate::tooie_actor_palette_end,player_buffers);
        require(word(r,at)==0xDA380002 && word(r,at+128)==0xD8380002,
            "close preserves supplied original load and pop");
        require(word(r,at+184)==0x6400000D && word(r,at+188)==1 &&
            word(r,player_buffers)==at+192,"title pays its one pop after original cleanup");
        require(!t.field(offsetof(TooieRenderBridgeState,active)) && !word(r,ac+56),"title close clears paid active state");
        require(t.field(offsetof(TooieRenderBridgeState,tripwire_count))==unsigned(tripwire),"owner tripwire is retained at paid close");
        t.f.cursor=at+192;
    }
    void refused(uint32_t reason) {
        auto* r=t.f.rdram;
        std::array<uint32_t,18> before{};
        for(uint32_t i=0;i<before.size();++i)before[i]=word(r,t.rec()+i*4);
        const uint32_t blocks=t.field(offsetof(TooieRenderBridgeState,next_block));
        const uint32_t extra=t.field(offsetof(TooieRenderBridgeState,seen_epoch))==t.field(offsetof(TooieRenderBridgeState,epoch))?
            t.field(offsetof(TooieRenderBridgeState,extra_bytes)):0;
        const uint32_t at=word(r,palette_cursor_slot),gfx=word(r,player_buffers),mtx=word(r,player_buffers+4);
        for(uint32_t offset=0;offset<32;offset+=4)put(r,at+offset,0xA55A1234);
        require(!begin(),"unsupported title input refuses before group");
        require(!word(r,ac+56) && !t.field(offsetof(TooieRenderBridgeState,active)),"title refusal leaves no open group");
        require(t.field(offsetof(TooieRenderBridgeState,silo_last_reason))==reason,"title refusal identifies exact boundary");
        require(t.field(offsetof(TooieRenderBridgeState,next_block))==blocks &&
            t.field(offsetof(TooieRenderBridgeState,extra_bytes))==extra && word(r,palette_cursor_slot)==at &&
            word(r,player_buffers)==gfx && word(r,player_buffers+4)==mtx,"title refusal spends no IDs/cursors/matrices");
        for(uint32_t i=0;i<before.size();++i)require(word(r,t.rec()+i*4)==before[i],"title precommit refusal preserves all history");
        for(uint32_t offset=0;offset<32;offset+=4)require(word(r,at+offset)==0xA55A1234,"title refusal emits zero commands");
    }
};

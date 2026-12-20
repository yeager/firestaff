#include "theron_v1_syscard_bm_write.h"
#include <string.h>

static unsigned word(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static bool memory_range(const TheronV1SceneColdMappedBus *b,unsigned address,unsigned n)
{
    if (!n || address>0xffffu || n>0x10000u-address ||
        (address&0x1fffu)+n>0x2000u) return false;
    unsigned bank=b->mpr[address>>13], offset=address&0x1fffu;
    if (bank>=0x68u && bank<=0x87u) return true;
    /* Exclude BIOS work area, zero page and stack through any RAM alias. */
    return bank>=0xf8u && bank<=0xfbu && offset>=0x300u;
}
static bool read_bytes(TheronV1SceneColdMappedBus *b,unsigned a,uint8_t *p,unsigned n)
{
    for (unsigned i=0;i<n;++i)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),p+i)) return false;
    return true;
}
static bool write_bytes(TheronV1SceneColdMappedBus *b,unsigned a,const uint8_t *p,unsigned n)
{
    for (unsigned i=0;i<n;++i)
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(a+i),p[i])) return false;
    return true;
}
static TheronV1BmWriteResult run(uint16_t vector,
    TheronV1SceneColdMappedBus *b,TheronV1BmWriteHandoff *out,bool preflight)
{
    if (vector!=0xe051u || !b || !b->bound || !out ||
        b->mpr[0]!=0xffu || b->mpr[1]<0xf8u || b->mpr[1]>0xfbu ||
        !b->storage.read_other || !b->storage.write_other)
        return THERON_V1_BM_WRITE_UNSUPPORTED;
    /* Preflight against the same caller-owned backup storage. No mapping
     * or hardware side effects occur until the supported case is known. */
    const uint8_t *ram=b->storage.backup_ram;
    if (!ram || b->storage.backup_size<2048u) return THERON_V1_BM_WRITE_UNSUPPORTED;
    bool formatted=!memcmp(ram,"HUBM",4);
    unsigned record=0, offset=0, length=0;
    bool create=false;
    unsigned grow=0;
    uint8_t payload[2032],name[12];
    if (formatted) {
        uint8_t zp[8];
        if (!read_bytes(b,0x20f8,zp,8)) return THERON_V1_BM_WRITE_UNSUPPORTED;
        unsigned name_addr=word(zp), data_addr=word(zp+2);
        length=word(zp+4); offset=word(zp+6);
        if (!memory_range(b,name_addr,12) || !memory_range(b,data_addr,length) ||
            length>sizeof payload || !read_bytes(b,name_addr,name,12) ||
            !read_bytes(b,data_addr,payload,length))
            return THERON_V1_BM_WRITE_UNSUPPORTED;
        unsigned limit=word(ram+4), used=word(ram+6);
        if (limit<0x8012u || limit>0x8800u || used<0x8010u || used>limit-2u)
            return THERON_V1_BM_WRITE_UNSUPPORTED;
        unsigned pos=16, end=used-0x8000u;
        while (pos<end) {
            if (end-pos<16u) return THERON_V1_BM_WRITE_UNSUPPORTED;
            unsigned size=word(ram+pos);
            if (size<16u || size>end-pos) return THERON_V1_BM_WRITE_UNSUPPORTED;
            unsigned sum=word(ram+pos+2);
            for (unsigned i=4;i<size;++i) sum+=ram[pos+i];
            if (sum&0xffffu) return THERON_V1_BM_WRITE_UNSUPPORTED;
            if (!record && !memcmp(ram+pos+4,name,12)) record=pos;
            pos+=size;
        }
        if (end>2046u || word(ram+end)!=0) return THERON_V1_BM_WRITE_UNSUPPORTED;
        if (!record) {
            /* $F95D calls $FAE2 to create the 16-byte name header at
             * the end of the directory. $F96D extends it by the
             * requested data length. Restrict this path to offset zero
             * and room for the new record and directory terminator.
             * The $FCD3 move may touch unused physical addresses beyond
             * the window, where the mapped bus ignores writes. */
            if (offset || length+18u>limit-used)
                return THERON_V1_BM_WRITE_UNSUPPORTED;
            record=end; create=true;
        } else if (offset>word(ram+record)-16u ||
            length!=word(ram+record)-16u-offset) {
            /* The resident DMS-SG.001 writer updates only one $86-byte
             * body. Preserve each slot's two padding bytes, the other
             * slots and the selected-slot byte. */
            static const uint8_t theron_name[12]={0,0x0b,'D','M','S','-','S','G','.','0','0','1'};
            unsigned size=word(ram+record);
            bool slot_body=length==0x86u && (size==0x1a9u || size==0x1a6u || size==0x1a3u) &&
                (offset==0u || offset==0x88u || offset==0x110u) &&
                !memcmp(name,theron_name,12);
            if (slot_body && offset+length<=size-16u) goto supported_record;
            /* System Card $F96D extends the JP $01A3 record by three
             * bytes for the third $86-byte body, moving subsequent
             * records and the terminator with $FCD3. */
            if (slot_body && size==0x1a3u && offset==0x110u) {
                grow=3u;
                if (grow>limit-used-2u) return THERON_V1_BM_WRITE_UNSUPPORTED;
                goto supported_record;
            }
            /* The JP file manager writes $0193 bytes. If an existing
             * DMS-SG.001 record has the US $0199-byte transport layout,
             * System Card 3 retains its size and six trailing bytes.
             * Admit only that exact named, zero-offset short write. */

            if (offset || length!=0x193u || word(ram+record)!=0x1a9u ||
                memcmp(name,theron_name,sizeof theron_name))
                return THERON_V1_BM_WRITE_UNSUPPORTED;
        }
supported_record: ;
    }
    if (preflight) return THERON_V1_BM_WRITE_WAIT;
    uint8_t saved[8]; memcpy(saved,b->mpr,8);
    if (!write_bytes(b,0x22b5,saved,8)) return THERON_V1_BM_WRITE_FAULT;
    b->mpr[4]=0xf7u;
    bool ok=theron_v1_scene_cold_bus_write(b,0x1807,0x80) &&
        theron_v1_scene_cold_bus_set_backup(b,true);
    uint8_t saved_a=0,signature_bytes[4],return_x=0,flags_mask=0,flags_bits=0;
    static const uint8_t signature[4]={'H','U','B','M'};
    if (ok) ok=read_bytes(b,0x8000,signature_bytes,4);
    if (ok && ((memcmp(signature_bytes,signature,4)==0)!=formatted)) ok=false;
    if (ok && !formatted) {
        for (int i=3;i>=0;--i)
            if (signature_bytes[i]!=signature[i]) {
                saved_a=signature_bytes[i]; return_x=(uint8_t)i;
                flags_mask=1u; flags_bits=saved_a>=signature[i] ? 1u : 0u;
                break;
            }
    }
    if (ok && formatted) {
        unsigned dest=0x8000u+record+16u+offset;
        if (create) {
            uint8_t header[16]={0},used_bytes[2];
            unsigned size=16u+length,used=0x8000u+record+size;
            header[0]=(uint8_t)size; header[1]=(uint8_t)(size>>8);
            memcpy(header+4,name,12);
            used_bytes[0]=(uint8_t)used; used_bytes[1]=(uint8_t)(used>>8);
            /* $FAE2 appends a 16-byte header. $F96D then expands
             * the last record and $FCD3 moves its trailing bytes.
             * The new directory terminator is zeroed by the source
             * even when unused physical BRAM contains old data. */
            for (unsigned i=length;ok && i>0;i--) {
                uint8_t v;
                ok=theron_v1_scene_cold_bus_read(b,(uint16_t)(dest+i-1u),&v) &&
                    theron_v1_scene_cold_bus_write(b,(uint16_t)(dest+length+i-1u),v);
            }
            const uint8_t terminator[2]={0,0};
            if (ok) ok=write_bytes(b,dest+length,terminator,2) &&
                write_bytes(b,0x8000u+record,header,sizeof header) &&
                write_bytes(b,0x8006u,used_bytes,2);
        }
        if (grow) {
            unsigned old_size=word(ram+record),used=word(ram+6);
            unsigned start=0x8000u+record+old_size;
            /* Move the directory suffix and its terminator backwards
             * through the live backup window before extending the header. */
            for (unsigned at=used+2u;ok && at>start;--at) {
                uint8_t v;
                ok=theron_v1_scene_cold_bus_read(b,(uint16_t)(at-1u),&v) &&
                    theron_v1_scene_cold_bus_write(b,(uint16_t)(at-1u+grow),v);
            }
            uint8_t size_bytes[2]={(uint8_t)(old_size+grow),(uint8_t)((old_size+grow)>>8)};
            uint8_t used_bytes[2]={(uint8_t)(used+grow),(uint8_t)((used+grow)>>8)};
            if (ok) ok=write_bytes(b,0x8000u+record,size_bytes,2) &&
                write_bytes(b,0x8006u,used_bytes,2);
        }
        if (ok) ok=write_bytes(b,dest,payload,length);
        if (ok) {
            unsigned size=word(ram+record),sum=0;
            for (unsigned i=4;ok && i<size;++i) {
                uint8_t value;
                ok=theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8000u+record+i),&value);
                if (ok) sum+=value;
            }
            /* $FA03 subtracts the 16-bit sum from zero. The final SBC
             * supplies C and V, retained through the VBlank wait. */
            unsigned low=sum&255u, high=(sum>>8)&255u;
            unsigned result_high=(0u-high-(low!=0u))&255u;
            flags_mask=0x41u;
            flags_bits=(uint8_t)(((sum&0xffffu)==0 ? 1u : 0u) |
                ((high & result_high & 0x80u) ? 0x40u : 0u));
            uint8_t zp[4];
            if (ok) ok=read_bytes(b,0x20f8u,zp,4);
            return_x=(uint8_t)(word(zp+2)>>13);
            uint16_t checksum=(uint16_t)(0u-sum);
            uint8_t bytes[2]={(uint8_t)checksum,(uint8_t)(checksum>>8)};
            if (ok) ok=write_bytes(b,0x8000u+record+2u,bytes,2);
        }
        const uint8_t zero[2]={0,0};
        if (ok) ok=write_bytes(b,0x22b3,zero,2);
    }
    memcpy(b->mpr,saved,8);
    uint8_t ignored;
    /* $FCA8 reads $1803 after restoring all MPRs. The CD owner supplies
     * that read and the physical I/O adapter clears the backup latch. */
    bool closed=theron_v1_scene_cold_bus_read(b,0x1803,&ignored) &&
        theron_v1_scene_cold_bus_set_backup(b,false);
    if (!ok || !closed) return THERON_V1_BM_WRITE_FAULT;
    *out=(TheronV1BmWriteHandoff){.saved_a=saved_a,
        .return_a=formatted ? 0u : 0xffu,.return_x=return_x,
        .flags_mask=flags_mask,.flags_bits=flags_bits,.continuation=0xfcac,
        .unwind_signature_failure=!formatted};
    return THERON_V1_BM_WRITE_WAIT;
}

bool theron_v1_syscard_bm_write_supported(uint16_t vector,TheronV1SceneColdMappedBus *b)
{
    TheronV1BmWriteHandoff h;
    return run(vector,b,&h,true)==THERON_V1_BM_WRITE_WAIT;
}
TheronV1BmWriteResult theron_v1_syscard_bm_write_begin(uint16_t vector,
    TheronV1SceneColdMappedBus *b,TheronV1BmWriteHandoff *out)
{
    return run(vector,b,out,false);
}

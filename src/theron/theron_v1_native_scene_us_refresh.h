/* $CCEF and $5D7D are shared by the US actor's collision paths.
 * The far call at $5D87 remains a separate owner. */
static bool us_refresh_pc(uint16_t pc)
{
    switch(pc) {
    case 0xccef: case 0xccf0: case 0xccf2: case 0xccf4:
    case 0xccf6: case 0xccf8: case 0xccfa:
    case 0xce03: case 0xceb9:
    case 0x5d7d: case 0x5d7f: case 0x5d82: case 0x5d84:
        return true;
    default: return false;
    }
}
static const uint8_t us_refresh_entry[]={0x48,0xa6,0x40,0xa4,0x41,0xa9,0xff,0x85,0x45,0x64,0x46,0x20,0x7d,0x5d};
static const uint8_t us_refresh_code[]={0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20,0x20,0xe3,0x45,0x41,0xc1,0x60};

static bool us_refresh_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *n)
{
    static const uint8_t outer[]={0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
    if(!b || !c || !n || b->mpr[2]!=0x68 || b->mpr[6]!=0x6d ||
       (c->p&0x28u) || !match(b,0x21f7,outer,sizeof outer) ||
       !match(b,0xccef,us_refresh_entry,sizeof us_refresh_entry) ||
       !match(b,0x5d7d,us_refresh_code,sizeof us_refresh_code)) return false;
    uint16_t pc=c->pc;
    if(pc>=0xccef && pc<=0xccfa) {
        if(c->sp!=(pc==0xccef?0xf6:0xf5)) return false;
    } else if(pc==0xce03 || pc==0xceb9) {
        if(c->sp!=0xf6 ||
           !(pc==0xce03 ? match(b,0xcdae,us_cdae_code,sizeof us_cdae_code) :
                            match(b,0xce15,us_ce15_code,sizeof us_ce15_code))) return false;
    } else {
        if(c->sp==0xf3) {
            if(!match(b,0x21f4,(const uint8_t[]){0xfc,0xcc},2)) return false;
        } else if(c->sp==0xf4) {
            uint8_t lo,hi;
            if(!rd(b,0x21f5,&lo) || !rd(b,0x21f6,&hi) || hi!=0xce ||
               (lo!=0x05 && lo!=0xbb)) return false;
        } else return false;
    }
    switch(pc) {
    case 0xccef: if(!push(b,c,c->a)) return false; ++c->pc; *n=3; break;
    case 0xccf0: case 0xccf2:
        if(!rd(b,pc==0xccf0?0x2040:0x2041,pc==0xccf0?&c->x:&c->y)) return false;
        nz(c,pc==0xccf0?c->x:c->y); c->pc+=2; *n=4; break;
    case 0xccf4: case 0x5d7d: case 0x5d82:
        c->a=0xff; nz(c,c->a); c->pc+=2; *n=2; break;
    case 0xccf6: case 0xccf8: case 0x5d7f: case 0x5d84: {
        uint16_t addr=pc==0xccf6?0x2045:pc==0xccf8?0x2046:
            pc==0x5d7f?0x2036:0x2037;
        if(!wr(b,addr,pc==0xccf8?0:c->a)) return false;
        c->pc+=pc==0xccf6 || pc==0xccf8?2:3;
        *n=pc==0xccf6 || pc==0xccf8?4:5; break;
    }
    case 0xccfa: case 0xce03: case 0xceb9:
        if(!call(b,c,0x5d7d)) return false; *n=7; break;
    default: return false;
    }
    return true;
}

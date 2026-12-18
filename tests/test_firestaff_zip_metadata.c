/* ZIP metadata tests use tiny local fixtures, never game data. */
#include "../src/shared/firestaff_zip_extract.c"
#include <assert.h>
#include <stdbool.h>

static void u16(uint8_t *b,unsigned n) { b[0]=(uint8_t)n; b[1]=(uint8_t)(n>>8); }
static void u32(uint8_t *b,unsigned n) { u16(b,n); u16(b+2,n>>16); }
static size_t fixture(uint8_t *b,bool duplicate,size_t *central)
{
    size_t offsets[2],p=0;
    const char *names[]={"disc/A.bin",duplicate ? "other/a.BIN" : "disc/B.bin"};
    memset(b,0,512);
    for(unsigned i=0;i<2;i++) {
        size_t n=strlen(names[i]); offsets[i]=p;
        u32(b+p,0x04034b50u); u32(b+p+18,1); u32(b+p+22,1);
        u16(b+p+26,(unsigned)n); memcpy(b+p+30,names[i],n);
        p+=30+n; b[p++]=(uint8_t)i;
    }
    *central=p;
    for(unsigned i=0;i<2;i++) {
        size_t n=strlen(names[i]);
        u32(b+p,0x02014b50u); u32(b+p+20,1); u32(b+p+24,1);
        u16(b+p+28,(unsigned)n); u32(b+p+42,(unsigned)offsets[i]);
        memcpy(b+p+46,names[i],n); p+=46+n;
    }
    u32(b+p,0x06054b50u); u16(b+p+8,2); u16(b+p+10,2);
    u32(b+p+12,(unsigned)(p-*central)); u32(b+p+16,(unsigned)*central);
    return p+22;
}
static int verify(const uint8_t *b,size_t n,const FirestaffZipExpectedMember *e,size_t count)
{
    FILE *f=tmpfile(); assert(f && fwrite(b,1,n,f)==n);
    int rc=zip_verify_members_file(f,e,count); fclose(f); return rc;
}
int main(void)
{
    uint8_t b[512]; size_t cd,n;
    FirestaffZipExpectedMember expected[]={{"a.BIN",1},{"B.bin",1}};
    n=fixture(b,false,&cd);
    assert(!verify(b,n,expected,2));
    expected[1].size=2; assert(verify(b,n,expected,2)); expected[1].size=1;
    expected[1].name="missing.bin"; assert(verify(b,n,expected,2));
    expected[1].name="A.BIN"; assert(verify(b,n,expected,2)); expected[1].name="B.bin";
    b[cd+8]=1; assert(verify(b,n,expected,2)); b[cd+8]=0;
    b[cd+10]=99; assert(verify(b,n,expected,2)); b[cd+10]=0;
    assert(verify(b,n-1,expected,2));
    n=fixture(b,true,&cd); assert(verify(b,n,expected,1));
    assert(firestaff_zip_verify_members(NULL,expected,2));
    return 0;
}

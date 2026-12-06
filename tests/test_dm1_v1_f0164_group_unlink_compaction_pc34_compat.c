/* Source-shaped structural regression, not original-media campaign parity.
 * DUNGEON.C F0164:1888-1903 compacts a sole-owner square; F0163:1801-1833
 * restores its sorted row. Include the real core to exercise the existing
 * transactional unlink/rollback rather than a test-only implementation. */
#ifndef UNLINK_REVIEW_CORE
#define UNLINK_REVIEW_CORE "../src/memory/memory_tick_orchestrator_pc34_compat.c"
#endif
#include UNLINK_REVIEW_CORE
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f, before;
#define GROUP_WITH_CELL ((unsigned short)0x9000)
static int setup(int capacity)
{
 RT_CHECK(rt_init(&f,0));
 RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x1000,THING_ENDOFLIST,0,1,1));
 RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,0,1,1));
 for(int m=0;m<2;m++)memset(f.squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,9);
 f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=capacity;
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,1,2,2));
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,GROUP_WITH_CELL,THING_ENDOFLIST,0,1,0));
 return 1;
}
static int compact_and_rollback(void)
{
 struct OrchThingUnlinkReceipt_Compat receipt;
 RT_CHECK(setup(8));before=f;
 RT_CHECK(orch_unlink_thing_from_square_with_receipt_compat(&f.world,0,1,0,0x1000,&receipt));
 RT_CHECK(!(f.squares[0][3]&DUNGEON_SQUARE_MASK_THING_LIST));
 RT_CHECK(f.heads[0]==0x0400&&f.heads[1]==THING_NONE);
 RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,2,2)==0x0400);
 for(int c=2;c<6;c++)RT_CHECK(f.columns[c]+1==before.columns[c]);
 RT_CHECK(orch_restore_unlinked_thing_receipt_compat(&f.world,&receipt));
 /* Includes raw/typed links, full Thing cell bits, both maps' flags,
  * every head/column, all world state, RNG and the unchanged source clock. */
 RT_CHECK(memcmp(&f,&before,sizeof(f))==0);
 return 1;
}
static int shared_rows(void)
{
 for(int head=0;head<2;head++){
  struct OrchThingUnlinkReceipt_Compat receipt;
  RT_CHECK(setup(8));
  RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,1,2,2));
  if(!head)RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,GROUP_WITH_CELL,THING_ENDOFLIST,0,1,0));
  RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x0400,THING_ENDOFLIST,0,1,0));
  if(!head)RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,GROUP_WITH_CELL,THING_ENDOFLIST,0,1,0));
  before=f;
  RT_CHECK(orch_unlink_thing_from_square_with_receipt_compat(&f.world,0,1,0,0x1000,&receipt));
  RT_CHECK(f.squares[0][3]&DUNGEON_SQUARE_MASK_THING_LIST);
  RT_CHECK(memcmp(f.columns,before.columns,sizeof(f.columns))==0);
  RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,0)==0x0400);
  RT_CHECK(orch_restore_unlinked_thing_receipt_compat(&f.world,&receipt));
  RT_CHECK(memcmp(&f,&before,sizeof(f))==0);
 }
 return 1;
}
static int full_table_rejection(void)
{
 struct OrchThingUnlinkReceipt_Compat receipt;
 RT_CHECK(setup(2));before=f; /* Every slot is initially occupied. */
 RT_CHECK(orch_unlink_thing_from_square_with_receipt_compat(&f.world,0,1,0,0x1000,&receipt));
 RT_CHECK(f.heads[1]==THING_NONE);
 /* The real destination linker rejects an invalid map; no fake callback. */
 RT_CHECK(!F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,GROUP_WITH_CELL,THING_ENDOFLIST,2,0,0));
 RT_CHECK(orch_restore_unlinked_thing_receipt_compat(&f.world,&receipt));
 RT_CHECK(memcmp(&f,&before,sizeof(f))==0);
 return 1;
}
static int bounded_churn(void)
{
 int map=0,x=1,y=0,moves=0;
 RT_CHECK(setup(2)); /* Two owners and exactly two compact rows. */
 for(int lap=0;lap<4;lap++)for(int m=0;m<2;m++)for(int nx=0;nx<3;nx++)for(int ny=0;ny<3;ny++){
  struct OrchThingUnlinkReceipt_Compat receipt;
  if((m==1&&nx==2&&ny==2)||(m==0&&nx==2&&ny==2)||(m==map&&nx==x&&ny==y))continue;
  RT_CHECK(orch_unlink_thing_from_square_with_receipt_compat(&f.world,map,x,y,0x1000,&receipt));
  RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,GROUP_WITH_CELL,THING_ENDOFLIST,m,nx,ny));
  map=m;x=nx;y=ny;moves++;
  RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,map,x,y)==GROUP_WITH_CELL);
  RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,2,2)==0x0400);
  int flagged=0;
  for(int a=0;a<2;a++)for(int i=0;i<9;i++)flagged+=(f.squares[a][i]&DUNGEON_SQUARE_MASK_THING_LIST)!=0;
  RT_CHECK(flagged==2&&f.things.squareFirstThingCount==2&&f.dungeon.header.squareFirstThingCount==2);
  RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
 }
 RT_CHECK(moves>32&&f.world.gameTick==100);
 return 1;
}
int main(void)
{
 if(!compact_and_rollback()||!shared_rows()||!full_table_rejection()||!bounded_churn())return 1;
 puts("PASS source sole/shared compaction, exact rollback and bounded full-table churn");
 return 0;
}

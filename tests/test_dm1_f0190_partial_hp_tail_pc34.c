/* Source-helper mismatch gate, not evidence of an actual gameplay death.
 * GROUP.C F0190:831-905 preserves the old tail HP on partial death; only
 * HP[killed..oldCount-1] is copied. F0189 full deletion is a separate owner. */
#include "memory_combat_pc34_compat.h"
#include <stdio.h>
#include <string.h>
static int passed,failed;
static void seed(struct DungeonGroup_Compat* g,int count) {
 static const unsigned short hp[4]={31,47,83,109};
 memset(g,0xa5,sizeof(*g));g->count=(unsigned char)count;g->cells=0xe4;
 memcpy(g->health,hp,sizeof(hp));g->behavior=6;g->direction=2;
}
static void record(const char* label,int count,int killed,int damage,int ok,
 const struct DungeonGroup_Compat* actual,const struct DungeonGroup_Compat* expected) {
 if(ok){++passed;return;}++failed;
 fprintf(stderr,"FAIL %s count%d killed%d damage%d HP[%u,%u,%u,%u] expected[%u,%u,%u,%u]\n",
 label,count,killed,damage,actual->health[0],actual->health[1],actual->health[2],actual->health[3],
 expected->health[0],expected->health[1],expected->health[2],expected->health[3]);
}
static void run(int count,int killed,int damage,int kind) {
 struct DungeonGroup_Compat g,initial,expected;
 struct CombatResult_Compat result={0},before;
 int outcome=-123,expectedOutcome;
 seed(&g,count);initial=g;expected=g;result.damageApplied=damage;before=result;
 if(kind==1) {
  /* Literal source stores: do not clear a word before copying or after.
   * Source Count is the last live index, not the number of creatures. */
  for(int i=killed;i<count;++i) {
   expected.health[i]=initial.health[i+1];
   unsigned mask=3u<<(2*i);
   expected.cells=(unsigned char)((expected.cells&~mask)|
       (((initial.cells>>(2*(i+1)))&3u)<<(2*i)));
  }
  expected.cells&=0x3f;expected.count=(unsigned char)(count-1);
  expectedOutcome=COMBAT_OUTCOME_KILLED_SOME_CREATURES;
 } else if(kind==2) {
  /* Preserve the existing pure-helper final-kill contract. This is not a
   * claim that the helper performs F0189's full four-word delete/clear. */
  expected.health[killed]=0;expectedOutcome=COMBAT_OUTCOME_KILLED_ALL_CREATURES;
 } else {
  expected.health[killed]=(unsigned short)(initial.health[killed]-damage);
  expectedOutcome=COMBAT_OUTCOME_KILLED_NO_CREATURES;
 }
 int rc=F0738_COMBAT_ApplyDamageToGroup_Compat(&result,&g,killed,&outcome);
 record(kind==1?"partial source copy":kind==2?"fullkill control":"nonlethal control",
 count,killed,damage,rc==1&&outcome==expectedOutcome&&
 !memcmp(&g,&expected,sizeof(g))&&!memcmp(&result,&before,sizeof(result)),&g,&expected);
}
int main(void) {
 /* Every legal partial-death slot, including all four killed indices,
  * with all physical HP words positive and distinguishable. */
 for(int count=1;count<=3;++count)for(int killed=0;killed<=count;++killed) {
  static const int hp[4]={31,47,83,109};
  run(count,killed,hp[killed],1);run(count,killed,hp[killed]+500,1);
 }
 for(int count=0;count<=3;++count)for(int slot=0;slot<=count;++slot) {
  run(count,slot,0,0);run(count,slot,7,0);
 }
 run(0,0,31,2);run(0,0,531,2);
 for(int invalid=-1;invalid<=4;invalid+=5) {
  struct DungeonGroup_Compat g,expected;struct CombatResult_Compat result={0};int outcome=-123;
  seed(&g,3);expected=g;result.damageApplied=999;
  int rc=F0738_COMBAT_ApplyDamageToGroup_Compat(&result,&g,invalid,&outcome);
  record("invalid slot control",3,invalid,999,rc==0&&outcome==-123&&!memcmp(&g,&expected,sizeof(g)),&g,&expected);
 }
 printf("F0190 partial HP source-helper: %d passed, %d failed\n",passed,failed);
 return failed!=0;
}

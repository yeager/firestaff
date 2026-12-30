# Independent original statement model; fixed boundary seeds only. No engine,
# media, compiled helper or seed enumeration. GROUP F0179/F0207/F0208/F0209,
# CHAMPION F0286/F0311 and BASE F0308. Frozen BEFORE any compilation.
import json
from pathlib import Path
class Rng:
 def __init__(self,seed):self.seed=seed;self.log=[]
 def rnd(self,n,label):
  self.seed=(self.seed*0xbb40e62d+11)&0xffffffff
  v=((self.seed>>8)&65535)%n
  self.log.append(dict(label=label,n=n,v=v,state=f'{self.seed:08x}'));return v

def aspect(r,graphic,anim,old,attacking,tick,label,couatl=False):
 a=old&0xc0;h=(graphic>>12)&3;v=(graphic>>14)&3
 if h:
  x=r.rnd(h,label+'.horizontal')
  if r.rnd(2,label+'.horizontalSign'):x=(-x)&7
  a|=x
 if v:
  x=r.rnd(v,label+'.vertical')
  if r.rnd(2,label+'.verticalSign'):x=(-x)&7
  a|=x<<3
 if attacking:
  if graphic&0x200:
   assert not(old&0x80) # All cases are first real C38, not animated-armour.
   if r.rnd(2,label+'.flipAttack'):a|=0x40
   else:a&=~0x40
  else:a&=~0x40
  a|=0x80;nibble=(anim>>8)&15
 else:
  if graphic&4:
   flip=r.rnd(2,label+'.flipNonAttack')
   if couatl:
    if flip:a^=0x40
   elif flip:a|=0x40
   else:a&=~0x40
  else:a&=~0x40
  a&=~0x80;nibble=(anim>>4)&15
 return a,tick+nibble+r.rnd(2,label+'.deadline')

def vector(name,creature,seed,alive=1,packed=0):
 # DEFS.H1574-1585: BaseHealth and Attack are DIFFERENT adjacent bytes.
 # Original DUNGEON.C G0243 I34E rows680/682/700/706; never use HP as Attack.
 stats={
  12:dict(GraphicInfo=0x6038,AnimationTicks=0x0132,MovementTicks=7,BaseHealth=20,Attack=22,Dexterity=80,Ranges=0x1013),
  2:dict(GraphicInfo=0x6198,AnimationTicks=0x0222,MovementTicks=3,BaseHealth=10,Attack=10,Dexterity=110,Ranges=0x1376),
  13:dict(GraphicInfo=0xb23d,AnimationTicks=0x0112,MovementTicks=5,BaseHealth=39,Attack=90,Dexterity=88,Ranges=0x1343),
  3:dict(GraphicInfo=0xb225,AnimationTicks=0x0113,MovementTicks=10,BaseHealth=40,Attack=58,Dexterity=80,Ranges=0x320a),
 }[creature]
 graphic=stats['GraphicInfo'];anim=stats['AnimationTicks'];movement=stats['MovementTicks']
 attack=stats['Attack'];ranges=stats['Ranges']>>12
 r=Rng(seed);a,_=aspect(r,graphic,anim,0,False,100,'F0183.aspect',creature==13)
 r.rnd(2,'C37.F0228');a,initialAspect=aspect(r,graphic,anim,a,False,101,'C37.F0179',creature==13)
 # Current direction already N, so source behavior request is exactly102.
 assert initialAspect>=102
 pre=r.seed;preAspect=a
 r.rnd(2,'C38.F0228')
 # GROUP.C2360-2375: a lone creature below full square size draws 16 bits.
 # Only the Couatl (Attributes 14A2) is full square here. Both close-range
 # groups are already centered and stay so; the packed Eye must not move.
 if creature!=13:
  criteria=r.rnd(65536,'C38.loneCreatureCell')
  assert not packed or criteria&0xc0
 roll=r.rnd(16,'C38.attackRange')+1;assert roll>=ranges
 target=0 if packed else r.rnd(2,'F0207.centeredCell')
 projectile=0;energy=0;thing=0;luck=120
 if ranges>1 and(packed or r.rnd(2,'F0207.closeCaster')):
  projectile=1;thing=0xff82 if r.rnd(8,'F0207.eyeSpell') else 0xff84
  energy=(attack>>2)+1;energy+=r.rnd(energy,'F0207.energy1');energy+=r.rnd(energy,'F0207.energy2');energy=max(20,min(255,energy))
 elif creature==2:
  r.rnd(4,'F0207.ATTACK_ANY_champion');assert not alive # Four empty cells; F0193 not entered.
 elif alive:
  r.rnd(2,'F0286.F0229.direction')
  dex=max(2,r.rnd(8,'F0311.dex'));high=100-r.rnd(8,'F0311.upper');low=1+r.rnd(8,'F0311.lower');dex=min(high,max(low,dex>>1))
  thresholdLower=r.rnd(32,'F0230.threshold')+stats['Dexterity']+2-32 # Even Archmaster16*2.
  assert dex<thresholdLower # Any legal post-PARRY source level takes Luck arm.
  lucky=bool(r.rnd(2,'F0308.coin') and r.rnd(100,'F0308.percent')>60)
  if not lucky:
   lucky=r.rnd(240,'F0308.liveRange')>60;luck=max(10,min(120,luck+(-2 if lucky else 2)))
  assert lucky # Fixed vectors stop before unverified full damage suffix.
 attackSoundSeed=r.seed
 a,at=aspect(r,graphic,anim,a,bool(projectile or alive),102,'F0207.thenF0179',creature==13)
 at+=initialAspect-102 # GROUP.C2461: the popped C38 carries these Ticks.
 bt=102+(anim&15)+r.rnd(2,'F0209.continuation')
 typ=33 if at<bt else 38;due=min(at,bt);delta=abs(at-bt)
 return dict(name=name,creature=creature,coldSeed=seed,alive=alive,packed=packed,
  preSeed=pre,preAspect=preAspect,finalSeed=r.seed,aspect=a,sourceType=typ,due=due,ticks=delta,
  priority=255-movement,projectile=projectile,projectileThing=thing,kineticEnergy=energy,
  targetCell=target,luck=luck,attackBoolean=int(bool(projectile or alive)),attackSoundSeed=attackSoundSeed,log=r.log)

# Seeds are the lowest ones for which this statement model reaches the named
# source branch (plus 0 where any seed will do). No engine value is used.
vectors=[vector('skeleton_lucky',12,0),vector('skeleton_no_target',12,0,0),
 vector('eye_center_projectile',3,6),vector('eye_center_melee',3,0),
 vector('eye_packed_distance2',3,0,packed=1),vector('giggler_no_target',2,0,0),vector('couatl_no_target',13,2,0)]
# Source G2003 ordinal11 -> COMBAT13; Eye ordinal0 uses SPELL16 only
# for projectiles. Couatl F0179/F0514 movement29 only on flip1/rest0.
for v in vectors:
 v['attackSound']=13 if v['creature']==12 and v['alive'] else 16 if v['projectile'] else -1
 flips=[x['v']for x in v['log']if x['label']=='F0207.thenF0179.flipNonAttack']
 v['aspectSound']=29 if v['creature']==13 and flips and flips[-1] else -1
 soundCalls=[x for x in v['log']if x['label']=='F0207.thenF0179.flipNonAttack']
 v['aspectSoundSeed']=int(soundCalls[-1]['state'],16) if v['aspectSound']>=0 else 0

# Source-shaped default branch, actual I34E G0243 Order/Grey BaseHealth180/Attack210,
# Dex130, ranges6369. Preselected cell2/distance2 consumes only two energy
# draws; MEDIA529 default is FIREBALL, legacy unsupported arm remains0.
def default_fireball():
 r=Rng(0);attack=210;energy=(attack>>2)+1;energy+=r.rnd(energy,'F0207.defaultEnergy1');energy+=r.rnd(energy,'F0207.defaultEnergy2')
 return dict(seed=0,finalSeed=r.seed,energy=max(20,min(255,energy)),thing=0xff80,attack=130,targetCell=2,log=r.log)
DEFAULT=default_fireball()
if __name__=='__main__':
 import argparse
 parser=argparse.ArgumentParser(description='Generate fixed original-source DM1 C38 vectors; no game data or engine execution.')
 parser.add_argument('--output-dir',type=Path,required=True,help='Explicit directory for the two generated vector files.')
 args=parser.parse_args()
 p=args.output_dir
 p.mkdir(parents=True,exist_ok=True)
 (p/'LITERAL-VECTORS.json').write_text(json.dumps({'status':'PRECOMPILE source literals; no runtime validation','vectors':vectors,'defaultFireball':DEFAULT},indent=2)+'\n')
 fields=['creature','coldSeed','alive','packed','preSeed','preAspect','finalSeed','aspect','sourceType','due','ticks','priority','projectile','projectileThing','kineticEnergy','targetCell','luck','attackBoolean','attackSound','aspectSound','attackSoundSeed','aspectSoundSeed']
 text='/* Generated only by independent literal_vectors.py before compile. */\nstruct C38Literal { int creature; uint32_t coldSeed; int alive,packed; uint32_t preSeed; int preAspect; uint32_t finalSeed; int aspect,sourceType,due,ticks,priority,projectile,projectileThing,kineticEnergy,targetCell,luck,attackBoolean,attackSound,aspectSound; uint32_t attackSoundSeed,aspectSoundSeed; };\nstatic const struct C38Literal c38_literals[]={\n'
 for v in vectors:text+='    {'+','.join((f'UINT32_C(0x{v[f]:08x})' if f in('coldSeed','preSeed','finalSeed','attackSoundSeed','aspectSoundSeed') else str(v[f]))for f in fields)+'}, /* '+v['name']+' */\n'
 text+='};\n';text+=f"#define C38_DEFAULT_ENERGY {DEFAULT['energy']}\n#define C38_DEFAULT_RNG UINT32_C(0x{DEFAULT['finalSeed']:08x})\n";(p/'dm1_native_c38_source_order_literals.h').write_text(text)
 print([(v['name'],hex(v['preSeed']),hex(v['finalSeed']),v['sourceType'],v['due'],v['ticks'],v['projectile'],v['luck'])for v in vectors])

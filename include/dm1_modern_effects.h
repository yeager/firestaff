#ifndef FIRESTAFF_DM1_MODERN_EFFECTS_H
#define FIRESTAFF_DM1_MODERN_EFFECTS_H

#include <stdint.h>

/* What a spell in flight or an explosion looks like in Modern. */
typedef enum {
    DM1_EFFECT_FIRE=1,  /* Fireball and fire explosion. */
    DM1_EFFECT_BOLT,    /* Lightning bolt. */
    DM1_EFFECT_ARC,     /* Lightning between the contacts of the Vi altar. */
    DM1_EFFECT_MAGIC,   /* Other spells and their explosions. */
    DM1_EFFECT_SPARKS,  /* Spell explosion. The caller draws its sparks. */
    DM1_EFFECT_SLIME,   /* A dense body without light of its own. */
    DM1_EFFECT_POISON,
    DM1_EFFECT_SMOKE,
    DM1_EFFECT_THING,   /* A thrown object. The caller draws it. */
    DM1_EFFECT_CAGE     /* The Fluxcage around a square. */
} Dm1ModernEffectKind;

enum { DM1_MODERN_EFFECT_MAX=48 };

/* The front face of the square of a cage, in source pixels of the page. It
 * can reach outside the page. */
typedef struct { float left,top,width,height; } Dm1ModernCage;

/* The pixels of 3D models, for effects behind them. Order holds the number of
 * the last effect that lies behind the model at each pixel, or 0. X, y, width
 * and height give its part of the view, in pixels of the scale. */
typedef struct {
    const uint8_t *order;
    int scale,x,y,width,height;
} Dm1ModernEffectCover;

/* Draw fire, light and smoke where the original drew the bitmaps of spells
 * and explosions (ReDMCSB DUNVIEW.C F0115). The canvas holds the finished
 * scene of the 224 x 136 view, scaled up, with 4 bytes per pixel. Owners
 * holds the number of the effect at each source pixel, from 1, or 0. Kinds
 * is indexed by that number. Colors holds RGB for each source pixel. The
 * light of an effect also falls on the scene around it. Middle is the
 * column where the party looks, which can lie outside a page beside the view.
 * Above and below are the source rows that the canvas has outside the page.
 * Cages is indexed like kinds and can be NULL without a DM1_EFFECT_CAGE. For
 * other effects it gives the whole box of a bitmap that the page may cut, or
 * zero width. Cover can be NULL. */
void dm1_modern_effects_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *owners,const uint8_t *kinds,int count,
    const uint8_t (*colors)[3],float middle,int above,int below,float seconds,
    const Dm1ModernCage *cages,const Dm1ModernEffectCover *cover);

/* How much of effect number the models hide at a place in source pixels of the
 * view, from 0 to 4. */
int dm1_modern_effect_hidden(const Dm1ModernEffectCover *cover,int number,float x,float y);

#endif

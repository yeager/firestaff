#ifndef NEXUS_V1_BKR_CONTINUE_PROJECTION_H
#define NEXUS_V1_BKR_CONTINUE_PROJECTION_H

#include "nexus_v1_champions.h"
#include "nexus_v1_saturn_bkr.h"

typedef struct {
    int level, x, y, direction;
} Nexus_V1_BkrContinuePose;

/* Decode cardinal headings using the retail vector producer and paired
 * movement captures. Noncardinal headings fail and leave the destination
 * unchanged. The caller must validate the map cell
 * against the loaded level before entering gameplay. */
int nexus_v1_bkr_continue_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_BkrContinuePose *pose);

/* Project the verified health, stamina and mana pairs and leader slot into an already bound
 * roster. The caller must have established that party slots correspond to
 * the retail records in the same order. No other champion fields are changed.
 * Failure leaves the pool unchanged. */
int nexus_v1_bkr_continue_apply_vitals(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_ChampionPool *pool);

#endif

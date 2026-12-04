/*
 * DM1 V1 Resurrection & Reincarnation System — Source-locked from ReDMCSB.
 *
 * See dm1_v1_resurrection_pc34_compat.h for full source references.
 */

#include "dm1_v1_resurrection_pc34_compat.h"

#include <stddef.h>
#include <string.h>

int DM1_V1_RebirthBonesPolicyFromGraphicsMd5(const char *graphicsMd5) {
    /* ReDMCSB TIMELINE.C F0255:1684-1687, BUG0_25/CHANGE8_03_FIX.
     * MEDIA346 includes I34E/I34M and A36M; early S1x, A2x, F20 and GS
     * retain orphan bones. These hashes are authenticated catalog identities. */
    static const char *reclaim[] = {
        "fa6b1aa29e191418713bf2cda93d962e", "f934d97e43e1ba6e5159839acbcd0611",
        "7f9458e4a3972d06e649a6fa85a7f34b"
    };
    static const char *preserve[] = {
        "b3cfd84e44cdf07ce2eeba47e87f772b", "7eee396993745e8af212f44d75ff6c1a",
        "5095a13692702235d2e74f6b2b1367a9", "9ce2eaf7a9e78620e3f17594437caffa",
        "2bdc5f431f84c0ece738f54dbd787c3b", "0d7af44dd14f383464288abdcec76afc",
        "6a2f135b53c2220f0251fa103e2a6e7e", "dd373954b3fb127db7387946131ea322",
        "0679e39da9dcc2e855cb33c6c64ddcb5", "491ca939f9abb33ceeb26619b841fe91",
        "c10c512f63461ebe79b5ac365115b61b", "edf47d7da5de8184604d6d80477ef01f",
        "b35931b55db649a1bd2d415b61b29801", "1045a36952e64eb2bc7b4c7b2965b112"
    };
    size_t i;
    if (!graphicsMd5) return DM1_REBIRTH_BONES_UNBOUND;
    for (i = 0; i < sizeof(reclaim)/sizeof(reclaim[0]); ++i)
        if (strcmp(graphicsMd5, reclaim[i]) == 0) return DM1_REBIRTH_BONES_RECLAIM;
    for (i = 0; i < sizeof(preserve)/sizeof(preserve[0]); ++i)
        if (strcmp(graphicsMd5, preserve[i]) == 0) return DM1_REBIRTH_BONES_PRESERVE_ORPHAN;
    return DM1_REBIRTH_BONES_UNBOUND;
}

/* -------- Small math helpers (same pattern as other phases) --------- */

static int16_t max_i16(int16_t a, int16_t b) {
    return (a > b) ? a : b;
}

/* ================================================================
 *  F0860: Bones creation parameters
 *  Source: CHAMPION.C F0319 — bones creation block
 *  ReDMCSB lines:
 *    L0964_T_Thing = F0166_DUNGEON_GetUnusedThing(
 *        MASK0x8000_CHAMPION_BONES | C10_THING_TYPE_JUNK);
 *    if (L0964_T_Thing == C0xFFFF_THING_NONE) {
 *    } else {
 *        L0966_ps_Junk->Type = C05_JUNK_BONES;
 *        L0966_ps_Junk->DoNotDiscard = C1_TRUE;
 *        L0966_ps_Junk->ChargeCount = P0661_ui_ChampionIndex;
 *        AL0962_ui_Cell = L0965_ps_Champion->Cell;
 *        F0267_MOVE_GetMoveResult_CPSCE(
 *            M015_THING_WITH_NEW_CELL(L0964_T_Thing, AL0962_ui_Cell),
 *            CM1_MAPX_NOT_ON_A_SQUARE, 0,
 *            G0306_i_PartyMapX, G0307_i_PartyMapY);
 *    }
 * ================================================================ */

BonesCreationResult_Compat F0860_RESURRECTION_ComputeBonesCreation_Compat(
    uint16_t championIndex,
    uint16_t championCell)
{
    BonesCreationResult_Compat result;
    result.junkType = DM1_JUNK_TYPE_BONES;    /* C05_JUNK_BONES */
    result.doNotDiscard = 1;                   /* C1_TRUE */
    result.chargeCount = (uint8_t)(championIndex & 0x03);
    result.cell = championCell;
    result.valid = 1;
    return result;
}

/* ================================================================
 *  F0861: Vi Altar rebirth trigger detection
 *  Source: CLIKVIEW.C F0374:
 *    if (L1146_B_DroppingIntoAnAlcove && G0287_B_FacingViAltar &&
 *        (F0033_OBJECT_GetIconIndex(L1142_T_Thing) ==
 *         C147_ICON_JUNK_CHAMPION_BONES)) {
 *        ... create C13_EVENT_VI_ALTAR_REBIRTH event ...
 *    }
 * ================================================================ */

int F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(
    int droppingIntoAlcove,
    int facingViAltar,
    int objectIconIndex)
{
    return (droppingIntoAlcove &&
            facingViAltar &&
            (objectIconIndex == DM1_ICON_CHAMPION_BONES)) ? 1 : 0;
}

/* ================================================================
 *  F0862: Extract champion index from bones
 *  Source: CLIKVIEW.C F0374:
 *    L1143_ps_Junk = (JUNK*)F0156_DUNGEON_GetThingData(L1142_T_Thing);
 *    L1147_s_Event.A.A.Priority = L1143_ps_Junk->ChargeCount;
 * ================================================================ */

uint8_t F0862_RESURRECTION_GetChampionIndexFromBones_Compat(
    uint8_t bonesChargeCount)
{
    return bonesChargeCount & 0x03;  /* Champion index 0..3 */
}

/* ================================================================
 *  F0863: Vi Altar rebirth health penalty
 *  Source: REVIVE.C F0283:
 *    AL0831_ui_MaximumHealth = L0832_ps_Champion->MaximumHealth;
 *    L0832_ps_Champion->CurrentHealth =
 *      (L0832_ps_Champion->MaximumHealth =
 *        F0025_MAIN_GetMaximumValue(25,
 *          AL0831_ui_MaximumHealth
 *            - (AL0831_ui_MaximumHealth >> 6) - 1)) >> 1;
 *
 *  The health penalty is: newMax = max(25, oldMax - oldMax/64 - 1)
 *  Current health is set to newMax / 2.
 * ================================================================ */

RebirthHealthResult_Compat F0863_RESURRECTION_ComputeRebirthHealth_Compat(
    int16_t currentMaxHealth)
{
    RebirthHealthResult_Compat result;
    int16_t penalty = (currentMaxHealth >> 6) + 1;
    result.newMaxHealth = max_i16(25, currentMaxHealth - penalty);
    result.newCurrentHealth = result.newMaxHealth >> 1;
    return result;
}

/* ================================================================
 *  F0864: Reincarnation stat changes (DM1 V1 — MEDIA265_S20E)
 *  Source: REVIVE.C F0282, inside
 *    if (P0598_i_Command == C161_COMMAND_CLICK_IN_PANEL_REINCARNATE):
 *
 *    F0281_CHAMPION_Rename(L0826_ps_Champion);          — UI (not ported)
 *    F0008_MAIN_ClearBytes(L0826_ps_Champion->Skills);  — skills zeroed
 *
 *    (MEDIA265_S20E — DM1 V1 Atari ST version):
 *    L0826_ps_Champion->CurrentHealth >>= 1;
 *    L0826_ps_Champion->MaximumHealth >>= 1;
 *    L0826_ps_Champion->CurrentStamina >>= 1;
 *    L0826_ps_Champion->MaximumStamina >>= 1;
 *    L0826_ps_Champion->CurrentMana >>= 1;
 *    L0826_ps_Champion->MaximumMana >>= 1;
 *
 *    (common — after MEDIA265 block):
 *    for (AL0823_ui_Counter = 0; AL0823_ui_Counter < 12; AL0823_ui_Counter++) {
 *        AL0824_ui_StatisticIndex = M002_RANDOM(7);
 *        L0826_ps_Champion->Statistics[AL0824_ui_StatisticIndex][C1_CURRENT]++;
 *        L0826_ps_Champion->Statistics[AL0824_ui_StatisticIndex][C0_MAXIMUM]++;
 *    }
 * ================================================================ */

ReincarnationResult_Compat F0864_RESURRECTION_ComputeReincarnation_Compat(
    int16_t maxHealth, int16_t currentHealth,
    int16_t maxStamina, int16_t currentStamina,
    int16_t maxMana, int16_t currentMana,
    const uint8_t rngValues[12])
{
    ReincarnationResult_Compat result;
    int i;

    /* Halve all vitals (DM1 V1 / MEDIA265_S20E) */
    result.newMaxHealth = maxHealth >> 1;
    result.newCurrentHealth = currentHealth >> 1;
    result.newMaxStamina = maxStamina >> 1;
    result.newCurrentStamina = currentStamina >> 1;
    result.newMaxMana = maxMana >> 1;
    result.newCurrentMana = currentMana >> 1;

    /* Clear stat increments */
    for (i = 0; i < 7; i++) {
        result.statIncrements[i] = 0;
    }

    /* 12 random stat increments: each rngValues[i] is pre-rolled RANDOM(7)
     * yielding a stat index 0..6. Both current and maximum are incremented. */
    for (i = 0; i < 12; i++) {
        uint8_t statIdx = rngValues[i] % 7;
        result.statIncrements[statIdx]++;
    }

    return result;
}

/* ================================================================
 *  F0865: Validate resurrect/reincarnate/cancel command
 *  Source: REVIVE.C F0282 entry:
 *    L0826_ps_Champion = &M516_CHAMPIONS[L0822_ui_ChampionIndex =
 *        G0305_ui_PartyChampionCount - 1];
 *    if (P0598_i_Command == C162_COMMAND_CLICK_IN_PANEL_CANCEL) { ... }
 *  A champion must exist (partyChampionCount >= 1) and command must be
 *  one of C160/C161/C162.
 * ================================================================ */

int F0865_RESURRECTION_IsCommandValid_Compat(
    int16_t command,
    uint16_t partyChampionCount)
{
    if (partyChampionCount == 0) return 0;
    if (command != DM1_COMMAND_RESURRECT &&
        command != DM1_COMMAND_REINCARNATE &&
        command != DM1_COMMAND_CANCEL) {
        return 0;
    }
    return 1;
}


/* ================================================================
 *  F0866: Hall of Champions portrait click route
 *  Source chain:
 *    COMMAND.C:2318-2324 dispatches C080 to F0377.
 *    CLIKVIEW.C:348-349 converts screen to viewport-relative coordinates.
 *    CLIKVIEW.C:406-431: empty hand + C05 front wall ornament + !alcove
 *      calls F0372.
 *    CLIKVIEW.C:21-25: F0372 targets the front square and opposite wall cell.
 *    MOVESENS.C:1392-1395 allows C127 even with no leader and requires cell match.
 *    MOVESENS.C:1501-1503 calls F0280 with sensor data.
 *    REVIVE.C:124-132 requires empty hand and party count < 4.
 *    REVIVE.C:272-276 sets candidate ordinal and increments party count.
 * ================================================================ */

CandidateChampionAddResult_Compat F0866_RESURRECTION_RouteChampionPortraitClick_Compat(
    const ChampionPortraitClickInput_Compat* in)
{
    CandidateChampionAddResult_Compat out;
    out.triggersCandidateAdd = 0;
    out.championPortraitIndex = 0;
    out.nextPartyChampionCount = in ? in->partyChampionCount : 0;
    out.candidateChampionOrdinal = 0;
    out.candidateChampionIndex = 0;
    out.setLeaderToFirstChampion = 0;

    if (!in) return out;
    if (in->command != DM1_COMMAND_CLICK_IN_DUNGEON_VIEW) return out;
    if (!in->leaderEmptyHanded) return out;
    if (!in->frontWallOrnamentHit) return out;
    if (in->facingAlcove) return out;
    if (!in->frontSquareInBounds) return out;
    if (in->sensorType != DM1_SENSOR_WALL_CHAMPION_PORTRAIT) return out;
    if (in->sensorCell != in->clickedWallCell) return out;
    if (in->partyChampionCount >= 4) return out;

    (void)in->leaderIndex; /* C127 explicitly bypasses the no-leader rejection. */
    out.triggersCandidateAdd = 1;
    out.championPortraitIndex = in->sensorData;
    out.candidateChampionIndex = in->partyChampionCount;
    out.candidateChampionOrdinal = in->partyChampionCount + 1;
    out.nextPartyChampionCount = in->partyChampionCount + 1;
    out.setLeaderToFirstChampion = (out.nextPartyChampionCount == 1) ? 1 : 0;
    return out;
}

/* ================================================================
 *  F0867: Candidate panel decision (Cancel / Resurrect / Reincarnate)
 *  Source: REVIVE.C F0282.
 *    744: candidate champion is at G0305_ui_PartyChampionCount - 1.
 *    745-757: Cancel clears candidate state and decrements party count.
 *    785-799: Resurrect/Reincarnate clear candidate state and disable mirror sensor.
 *    806-835: Reincarnate applies extra stat/skill changes (F0864 handles math).
 * ================================================================ */

MirrorSensorDisableResult_Compat F0867a_RESURRECTION_DisableFirstMirrorSensor_Compat(
    const MirrorThing_Compat* things,
    uint16_t thingCount)
{
    MirrorSensorDisableResult_Compat out;
    uint16_t i;

    out.foundSensor = 0;
    out.disabledThingIndex = -1;
    out.disabledOldSensorType = DM1_SENSOR_DISABLED;
    out.disabledNewSensorType = DM1_SENSOR_DISABLED;

    if (!things) return out;

    for (i = 0; i < thingCount; ++i) {
        if (things[i].thingType == DM1_THING_TYPE_SENSOR) {
            out.foundSensor = 1;
            out.disabledThingIndex = (int)i;
            out.disabledOldSensorType = things[i].sensorType;
            out.disabledNewSensorType = DM1_SENSOR_DISABLED;
            return out;
        }
    }
    return out;
}

CandidatePanelResult_Compat F0867_RESURRECTION_ProcessCandidatePanelCommand_Compat(
    CandidatePanelState_Compat state,
    int16_t command)
{
    CandidatePanelResult_Compat out;
    out.valid = 0;
    out.cancelled = 0;
    out.resurrected = 0;
    out.reincarnated = 0;
    out.disablesMirrorSensor = 0;
    out.candidateChampionIndex = 0;
    out.nextPartyChampionCount = state.partyChampionCount;
    out.nextCandidateChampionOrdinal = state.candidateChampionOrdinal;

    if (state.partyChampionCount == 0) return out;
    if (state.candidateChampionOrdinal == 0) return out;
    if (state.candidateChampionOrdinal != state.partyChampionCount) return out;
    if (command != DM1_COMMAND_RESURRECT &&
        command != DM1_COMMAND_REINCARNATE &&
        command != DM1_COMMAND_CANCEL) {
        return out;
    }

    out.valid = 1;
    out.candidateChampionIndex = state.partyChampionCount - 1;
    out.nextCandidateChampionOrdinal = 0;

    if (command == DM1_COMMAND_CANCEL) {
        out.cancelled = 1;
        out.nextPartyChampionCount = state.partyChampionCount - 1;
        return out;
    }

    out.disablesMirrorSensor = 1;
    out.nextPartyChampionCount = state.partyChampionCount;
    if (command == DM1_COMMAND_RESURRECT) {
        out.resurrected = 1;
    } else {
        out.reincarnated = 1;
    }
    return out;
}

HocMirrorCandidateSelectionReceipt_Compat
F0871_RESURRECTION_BuildHocMirrorCandidateSelectionReceipt_Compat(
    const ChampionPortraitClickInput_Compat* click,
    int originalChampionRecordAvailable,
    int c026PortraitAtlasAvailable,
    int candidatePanelAlreadyActive)
{
    HocMirrorCandidateSelectionReceipt_Compat out;
    CandidateChampionAddResult_Compat routed;

    memset(&out, 0, sizeof(out));
    if (!click || candidatePanelAlreadyActive ||
        !originalChampionRecordAvailable || !c026PortraitAtlasAvailable) {
        return out;
    }

    routed = F0866_RESURRECTION_RouteChampionPortraitClick_Compat(click);
    if (!routed.triggersCandidateAdd) {
        return out;
    }

    out.valid = 1;
    out.triggersCandidateAdd = 1;
    out.mirrorOrdinal = routed.championPortraitIndex;
    out.candidateChampionIndex = routed.candidateChampionIndex;
    out.candidateChampionOrdinal = routed.candidateChampionOrdinal;
    out.partyChampionCountBefore = click->partyChampionCount;
    out.partyChampionCountAfter = routed.nextPartyChampionCount;
    out.setLeaderToFirstChampion = routed.setLeaderToFirstChampion;
    out.requiresOriginalChampionRecord = 1;
    out.requiresC026PortraitAtlas = 1;
    out.opensCandidatePanel = 1;
    return out;
}

HocMirrorCandidateFinalizeReceipt_Compat
F0872_RESURRECTION_BuildHocMirrorCandidateFinalizeReceipt_Compat(
    CandidatePanelState_Compat state,
    int16_t command,
    int renameAccepted)
{
    HocMirrorCandidateFinalizeReceipt_Compat out;
    CandidatePanelResult_Compat panel;

    memset(&out, 0, sizeof(out));
    panel = F0867_RESURRECTION_ProcessCandidatePanelCommand_Compat(
        state, command);
    if (!panel.valid) {
        return out;
    }
    if (command == DM1_COMMAND_REINCARNATE && !renameAccepted) {
        out.renameRequiredBeforeFinalize = 1;
        out.candidateChampionIndex = panel.candidateChampionIndex;
        out.nextPartyChampionCount = panel.nextPartyChampionCount;
        out.nextCandidateChampionOrdinal = state.candidateChampionOrdinal;
        return out;
    }

    out.valid = 1;
    out.cancelled = panel.cancelled;
    out.resurrected = panel.resurrected;
    out.reincarnated = panel.reincarnated;
    out.renameRequiredBeforeFinalize = 0;
    out.candidateChampionIndex = panel.candidateChampionIndex;
    out.nextPartyChampionCount = panel.nextPartyChampionCount;
    out.nextCandidateChampionOrdinal = panel.nextCandidateChampionOrdinal;
    out.disablesMirrorSensor = panel.disablesMirrorSensor;
    out.requiresFirstMirrorSensorOwner = panel.disablesMirrorSensor;
    return out;
}

HocMirrorCandidateRuntimeReceipt_Compat
F0873_RESURRECTION_BuildHocMirrorCandidateRuntimeReceipt_Compat(
    const HocMirrorCandidateRuntimeInput_Compat *input,
    int16_t command)
{
    HocMirrorCandidateRuntimeReceipt_Compat out;

    memset(&out, 0, sizeof(out));
    if (!input) {
        return out;
    }

    if (command == DM1_COMMAND_CLICK_IN_DUNGEON_VIEW) {
        out.selection =
            F0871_RESURRECTION_BuildHocMirrorCandidateSelectionReceipt_Compat(
                input->click,
                input->originalChampionRecordAvailable,
                input->c026PortraitAtlasAvailable,
                input->candidatePanelAlreadyActive);
        if (!out.selection.valid || !input->c040PanelGraphicAvailable) {
            return out;
        }

        /* F0280 publishes G0299 and PANEL.C draws C040 for the same C127
         * ordinal.  Do not permit a host-supplied panel or portrait here. */
        out.valid = 1;
        out.sourceOwned = 1;
        out.opensCandidatePanel = 1;
        out.keepsCandidatePanelOpen = 1;
        out.drawC026Portrait = 1;
        out.drawC040Panel = 1;
        out.mirrorOrdinal = out.selection.mirrorOrdinal;
        out.candidateChampionIndex = out.selection.candidateChampionIndex;
        out.nextPartyChampionCount = out.selection.partyChampionCountAfter;
        out.nextCandidateChampionOrdinal =
            out.selection.candidateChampionOrdinal;
        return out;
    }

    if (command != DM1_COMMAND_RESURRECT &&
        command != DM1_COMMAND_REINCARNATE &&
        command != DM1_COMMAND_CANCEL) {
        return out;
    }

    /* REVIVE.C F0282 consumes the appended G0305 slot.  A changed or absent
     * C127 identity is never allowed to finalize a different mirror. */
    if (!input->activeMirrorSourceBound ||
        input->panelState.candidateChampionOrdinal == 0u ||
        input->panelState.candidateChampionOrdinal !=
            input->panelState.partyChampionCount) {
        return out;
    }

    out.finalization =
        F0872_RESURRECTION_BuildHocMirrorCandidateFinalizeReceipt_Compat(
            input->panelState, command, input->renameAccepted);
    out.mirrorOrdinal = input->activeMirrorOrdinal;
    out.candidateChampionIndex = out.finalization.candidateChampionIndex;
    out.nextPartyChampionCount = out.finalization.nextPartyChampionCount;
    out.nextCandidateChampionOrdinal =
        out.finalization.nextCandidateChampionOrdinal;

    if (out.finalization.renameRequiredBeforeFinalize) {
        /* C161 cannot consume C040 until F0281 has accepted a source rename. */
        out.valid = 1;
        out.sourceOwned = 1;
        out.keepsCandidatePanelOpen = 1;
        out.drawC026Portrait = input->c026PortraitAtlasAvailable ? 1 : 0;
        out.drawC040Panel = input->c040PanelGraphicAvailable ? 1 : 0;
        out.awaitsRename = 1;
        out.nextPartyChampionCount = input->panelState.partyChampionCount;
        out.nextCandidateChampionOrdinal =
            input->panelState.candidateChampionOrdinal;
        return out;
    }
    if (!out.finalization.valid) {
        return out;
    }
    if (out.finalization.requiresFirstMirrorSensorOwner &&
        !input->firstMirrorSensorOwnerAvailable) {
        return out;
    }

    out.valid = 1;
    out.sourceOwned = 1;
    out.clearsCandidatePanel = 1;
    out.clearStalePanelPayload = 1;
    out.disablesMirrorSensor = out.finalization.disablesMirrorSensor;
    if (out.finalization.cancelled) {
        /* C162 removes the provisional party slot but leaves C127 live. */
        if (!input->c026PortraitAtlasAvailable) {
            memset(&out, 0, sizeof(out));
            return out;
        }
        out.restoreC127MirrorPortrait = 1;
        out.drawC026Portrait = 1;
    }
    return out;
}

/* ================================================================
 *  F0868: Vi altar full-cycle transition
 *  Source chain:
 *    CLIKVIEW.C F0374 lines 173-186 creates C13_EVENT_VI_ALTAR_REBIRTH
 *      with Priority=JUNK.ChargeCount and Effect=C02_EFFECT_TOGGLE.
 *    TIMELINE.C lines 1665-1698 consumes step 2 -> step 1 -> step 0:
 *      step 2 creates C0xFFE4 rebirth explosion and delays 5 ticks;
 *      step 1 unlinks matching champion bones by cell/icon/ChargeCount;
 *      step 0 calls F0283_CHAMPION_ViAltarRebirth(priority).
 *    REVIVE.C F0283 lines 915-937 moves the champion to the first free
 *      cell when the old cell is occupied, applies the health penalty,
 *      copies G0308_i_PartyDirection, marks action/status/icon redraw
 *      attributes, and draws the champion state.
 * ================================================================ */

ViAltarFullCycleResult_Compat F0868_RESURRECTION_RunViAltarFullCycle_Compat(
    const ViAltarFullCycleInput_Compat* in)
{
    ViAltarFullCycleResult_Compat out;
    RebirthHealthResult_Compat health;
    uint16_t cell;

    out.eventCreated = 0;
    out.eventType = 0;
    out.eventPriority = 0;
    out.eventEffect = 0;
    out.step2ExplosionThing = 0;
    out.step2ExplosionType = 0;
    out.step2DelayTicks = 0;
    out.step1BonesMatched = 0;
    out.step1BonesUnlinked = 0;
    out.revived = 0;
    out.championIndex = in ? in->championIndex : 0;
    out.finalCell = in ? in->oldChampionCell : 0;
    out.finalMaximumHealth = in ? in->maximumHealth : 0;
    out.finalCurrentHealth = 0;
    out.finalDirection = in ? in->partyDirection : 0;
    out.dirtyAttributes = 0;

    if (!in) return out;
    if (!F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(
            in->droppingIntoAlcove, in->facingViAltar, in->objectIconIndex)) {
        return out;
    }

    out.eventCreated = 1;
    out.eventType = DM1_EVENT_TYPE_VI_ALTAR_REBIRTH;
    out.eventPriority = F0862_RESURRECTION_GetChampionIndexFromBones_Compat(
        in->bonesChargeCount);
    out.eventEffect = DM1_EFFECT_TOGGLE;

    out.step2ExplosionThing = DM1_EXPLOSION_REBIRTH_STEP1;
    out.step2ExplosionType = DM1_EXPLOSION_TYPE_REBIRTH_STEP1;
    out.step2DelayTicks = 5;

    out.step1BonesMatched =
        (in->objectIconIndex == DM1_ICON_CHAMPION_BONES) &&
        (out.eventPriority == in->championIndex) &&
        (in->bonesCell <= 3);
    if (!out.step1BonesMatched) return out;

    out.step1BonesUnlinked = 1;
    out.revived = 1;
    out.championIndex = out.eventPriority;

    cell = in->oldChampionCell;
    if (cell <= 3 && (in->occupiedCellMask & (uint16_t)(1u << cell))) {
        uint16_t probe;
        for (probe = 0; probe < 4; ++probe) {
            if ((in->occupiedCellMask & (uint16_t)(1u << probe)) == 0) {
                cell = probe;
                break;
            }
        }
    }
    out.finalCell = cell;

    health = F0863_RESURRECTION_ComputeRebirthHealth_Compat(in->maximumHealth);
    out.finalMaximumHealth = health.newMaxHealth;
    out.finalCurrentHealth = health.newCurrentHealth;
    out.finalDirection = in->partyDirection;
    out.dirtyAttributes =
        DM1_CHAMPION_ATTR_ACTION_HAND |
        DM1_CHAMPION_ATTR_STATUS_BOX |
        DM1_CHAMPION_ATTR_ICON;
    return out;
}

DecodedChampionValueResult_Compat F0869_RESURRECTION_DecodeChampionValue_Compat(
    const char* text,
    uint16_t characterCount)
{
    DecodedChampionValueResult_Compat out;
    uint16_t i;

    out.valid = 0;
    out.value = 0;
    out.consumedCharacterCount = 0;

    if (!text || characterCount == 0 || characterCount > 4) {
        return out;
    }
    for (i = 0; i < characterCount; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (c < 'A' || c > 'P') {
            return out;
        }
        out.value = (uint16_t)((out.value << 4) + (uint16_t)(c - 'A'));
    }
    out.valid = 1;
    out.consumedCharacterCount = characterCount;
    return out;
}

static int copy_materialized_text_pc34(
    const char *source,
    size_t sourceLength,
    char *destination,
    size_t destinationCapacity)
{
    if (!source || !destination || sourceLength == 0 ||
        sourceLength + 1u > destinationCapacity) {
        return 0;
    }
    memcpy(destination, source, sourceLength);
    destination[sourceLength] = '\0';
    return 1;
}

int dm1_v1_resurrection_materialize_candidate_text_stats_pc34(
    const char *encodedName,
    size_t encodedNameLength,
    const char *encodedTitle,
    size_t encodedTitleLength,
    const char *encodedHealth,
    const char *encodedStamina,
    const char *encodedMana,
    const char *encodedStatistics,
    size_t encodedStatisticsLength,
    int sourceBytesProven,
    char *outName,
    size_t outNameCapacity,
    char *outTitle,
    size_t outTitleCapacity,
    uint16_t outVitals[3],
    uint16_t outStatistics[7])
{
    DecodedChampionValueResult_Compat decodedHealth;
    DecodedChampionValueResult_Compat decodedStamina;
    DecodedChampionValueResult_Compat decodedMana;
    uint16_t decodedStatistics[7];
    size_t statisticIndex;

    if (!sourceBytesProven || !encodedHealth || !encodedStamina ||
        !encodedMana || !encodedStatistics || !outVitals || !outStatistics ||
        encodedStatisticsLength != 14u) {
        return 0;
    }

    decodedHealth = F0869_RESURRECTION_DecodeChampionValue_Compat(
        encodedHealth, 4);
    decodedStamina = F0869_RESURRECTION_DecodeChampionValue_Compat(
        encodedStamina, 4);
    decodedMana = F0869_RESURRECTION_DecodeChampionValue_Compat(
        encodedMana, 4);
    if (!decodedHealth.valid || !decodedStamina.valid || !decodedMana.valid) {
        return 0;
    }

    for (statisticIndex = 0; statisticIndex < 7u; ++statisticIndex) {
        DecodedChampionValueResult_Compat decoded =
            F0869_RESURRECTION_DecodeChampionValue_Compat(
                encodedStatistics + statisticIndex * 2u, 2);
        if (!decoded.valid) {
            return 0;
        }
        decodedStatistics[statisticIndex] = decoded.value;
    }

    if (!copy_materialized_text_pc34(encodedName, encodedNameLength,
                                     outName, outNameCapacity) ||
        !copy_materialized_text_pc34(encodedTitle, encodedTitleLength,
                                     outTitle, outTitleCapacity)) {
        return 0;
    }

    outVitals[0] = decodedHealth.value;
    outVitals[1] = decodedStamina.value;
    outVitals[2] = decodedMana.value;
    for (statisticIndex = 0; statisticIndex < 7u; ++statisticIndex) {
        outStatistics[statisticIndex] = decodedStatistics[statisticIndex];
    }
    return 1;
}

ResetDataToStartGamePlan_Compat F0870_RESURRECTION_ResetDataToStartGamePlan_Compat(
    const ResetDataToStartGameInput_Compat* in)
{
    ResetDataToStartGamePlan_Compat out;

    out.nextLeaderHandThing = DM1_RESET_LEADER_HAND_THING_NONE;
    out.nextLeaderHandIconIndex = DM1_RESET_LEADER_HAND_ICON_NONE;
    out.leaderEmptyHanded = 1;
    out.callsSetPointer = 0;
    out.callsPutObjectInLeaderHand = 0;
    out.putObjectThing = DM1_RESET_LEADER_HAND_THING_NONE;
    out.putObjectSetMousePointer = 0;
    out.clearAttributesChampionCount = 0;
    out.clearAttributesMask = 0;
    out.callsDrawAllChampionStates = 0;
    out.drawAllChampionStatesMask = 0;
    out.callsSetLeader = 0;
    out.setLeaderChampionIndex = DM1_CHAMPION_NONE;
    out.callsSetMagicCasterAndDrawSpellArea = 0;
    out.setMagicCasterChampionIndex = DM1_CHAMPION_NONE;

    if (!in) {
        return out;
    }

    if (in->newGame) {
        return out;
    }

    out.nextLeaderHandThing = in->leaderHandThing;
    out.nextLeaderHandIconIndex = in->leaderHandIconIndex;
    if (in->leaderHandThing == DM1_RESET_LEADER_HAND_THING_NONE) {
        out.nextLeaderHandIconIndex = DM1_RESET_LEADER_HAND_ICON_NONE;
        out.leaderEmptyHanded = 1;
        out.callsSetPointer = 1;
    } else {
        out.leaderEmptyHanded = 0;
        out.callsPutObjectInLeaderHand = 1;
        out.putObjectThing = in->leaderHandThing;
        out.putObjectSetMousePointer = 1;
    }

    out.clearAttributesChampionCount =
        (in->partyChampionCount > 4u) ? 4u : in->partyChampionCount;
    out.clearAttributesMask = DM1_RESET_CLEAR_ALL_CHAMPION_ATTRS_MASK;
    out.callsDrawAllChampionStates = 1;
    out.drawAllChampionStatesMask = DM1_RESET_DIRTY_CHAMPION_MASK;

    if (in->leaderIndex != DM1_CHAMPION_NONE) {
        out.callsSetLeader = 1;
        out.setLeaderChampionIndex = in->leaderIndex;
    }
    if (in->magicCasterChampionIndex != DM1_CHAMPION_NONE) {
        out.callsSetMagicCasterAndDrawSpellArea = 1;
        out.setMagicCasterChampionIndex = in->magicCasterChampionIndex;
    }
    return out;
}

/* -------- Evidence / invariant -------------------------------------- */

const char* dm1_v1_resurrection_GetEvidence(void) {
    return "REVIVE.C:F0280-F0283 resurrection altar processing, "
           "REVIVE.C:F0279:11-45 A..P nibble decode for mirror health/stamina/mana/stat values, "
           "REVIVE.C:F0280 text/stat materialization consumes caller-owned "
           "source-proven candidate text and A..P encoded vital/stat fields, "
           "C080->CLIKVIEW.C:F0377->F0372->MOVESENS.C:F0275 C127->F0280 candidate path; "
           "bones->champion, reincarnation stat halving (MEDIA265_S20E). "
           "CHAMPRST.C:F0278 reset-to-start-game leader-hand, champion dirty-attribute clear, "
           "F0293 action/status/icon redraw, leader restore, and magic-caster restore plan. "
           "CHAMPION.C:F0319 bones creation (Type=C05, ChargeCount=champIdx). "
           "CLIKVIEW.C:F0374 alcove+ViAltar bones detection, "
           "C13_EVENT_VI_ALTAR_REBIRTH event creation. "
           "TIMELINE.C:1665-1698 processes Vi altar step 2/1/0, removes "
           "matching bones by cell/icon/ChargeCount, and calls REVIVE.C:F0283. "
           "REVIVE.C:794-799 BUG0_87 first C03 sensor on mirror square is disabled. "
           "DEFS.H: C05_JUNK_BONES, C147_ICON_JUNK_CHAMPION_BONES, "
           "C160/C161/C162 commands, MASK0x8000_CHAMPION_BONES.";
}

unsigned int dm1_v1_resurrection_GetInvariant(void) {
    /* Verify key constants match ReDMCSB DEFS.H */
    int ok = 1;
    ok = ok && (DM1_JUNK_TYPE_BONES == 5);
    ok = ok && (DM1_ICON_CHAMPION_BONES == 147);
    ok = ok && (DM1_EVENT_TYPE_VI_ALTAR_REBIRTH == 13);
    ok = ok && (DM1_COMMAND_RESURRECT == 160);
    ok = ok && (DM1_COMMAND_REINCARNATE == 161);
    ok = ok && (DM1_COMMAND_CANCEL == 162);
    ok = ok && (DM1_COMMAND_CLICK_IN_DUNGEON_VIEW == 80);
    ok = ok && (DM1_SENSOR_DISABLED == 0);
    ok = ok && (DM1_SENSOR_WALL_CHAMPION_PORTRAIT == 127);
    ok = ok && (DM1_THING_TYPE_TEXTSTRING == 2);
    ok = ok && (DM1_THING_TYPE_SENSOR == 3);
    ok = ok && (DM1_EFFECT_TOGGLE == 2);
    ok = ok && (DM1_EXPLOSION_TYPE_REBIRTH_STEP1 == 100);
    ok = ok && (DM1_EXPLOSION_TYPE_REBIRTH_STEP2 == 101);
    ok = ok && (DM1_CHAMPION_ATTR_ICON == 0x0400);
    ok = ok && (DM1_CHAMPION_ATTR_STATUS_BOX == 0x1000);
    ok = ok && (DM1_CHAMPION_ATTR_ACTION_HAND == 0x8000);
    ok = ok && (DM1_RESET_DIRTY_CHAMPION_MASK == 0x9400u);

    /* Verify rebirth health: max=100 → max(25, 100-100/64-1) = max(25,98) = 98, current=49 */
    {
        RebirthHealthResult_Compat h = F0863_RESURRECTION_ComputeRebirthHealth_Compat(100);
        ok = ok && (h.newMaxHealth == 98);
        ok = ok && (h.newCurrentHealth == 49);
    }

    /* Verify rebirth health floor: max=25 → max(25, 25-25/64-1) = max(25,24) = 25, current=12 */
    {
        RebirthHealthResult_Compat h = F0863_RESURRECTION_ComputeRebirthHealth_Compat(25);
        ok = ok && (h.newMaxHealth == 25);
        ok = ok && (h.newCurrentHealth == 12);
    }

    /* Verify bones creation */
    {
        BonesCreationResult_Compat b = F0860_RESURRECTION_ComputeBonesCreation_Compat(2, 3);
        ok = ok && (b.junkType == 5);
        ok = ok && (b.doNotDiscard == 1);
        ok = ok && (b.chargeCount == 2);
        ok = ok && (b.cell == 3);
        ok = ok && (b.valid == 1);
    }

    /* Verify Vi Altar trigger */
    ok = ok && (F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(1, 1, 147) == 1);
    ok = ok && (F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(0, 1, 147) == 0);
    ok = ok && (F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(1, 0, 147) == 0);
    ok = ok && (F0861_RESURRECTION_ShouldTriggerViAltarRebirth_Compat(1, 1, 100) == 0);

    /* Verify one full Vi altar cycle: champion 2, old cell occupied, first free cell 2. */
    {
        ViAltarFullCycleInput_Compat in;
        ViAltarFullCycleResult_Compat r;
        in.championIndex = 2;
        in.oldChampionCell = 1;
        in.occupiedCellMask = 0x0Bu;
        in.partyDirection = 3;
        in.maximumHealth = 100;
        in.droppingIntoAlcove = 1;
        in.facingViAltar = 1;
        in.objectIconIndex = DM1_ICON_CHAMPION_BONES;
        in.bonesChargeCount = 2;
        in.bonesCell = 3;
        r = F0868_RESURRECTION_RunViAltarFullCycle_Compat(&in);
        ok = ok && (r.eventCreated == 1);
        ok = ok && (r.eventType == DM1_EVENT_TYPE_VI_ALTAR_REBIRTH);
        ok = ok && (r.eventPriority == 2);
        ok = ok && (r.eventEffect == DM1_EFFECT_TOGGLE);
        ok = ok && (r.step2ExplosionThing == DM1_EXPLOSION_REBIRTH_STEP1);
        ok = ok && (r.step2ExplosionType == DM1_EXPLOSION_TYPE_REBIRTH_STEP1);
        ok = ok && (r.step2DelayTicks == 5);
        ok = ok && (r.step1BonesUnlinked == 1);
        ok = ok && (r.revived == 1);
        ok = ok && (r.finalCell == 2);
        ok = ok && (r.finalMaximumHealth == 98);
        ok = ok && (r.finalCurrentHealth == 49);
        ok = ok && (r.finalDirection == 3);
        ok = ok && (r.dirtyAttributes == 0x9400u);
    }

    /* Verify champion index from bones */
    ok = ok && (F0862_RESURRECTION_GetChampionIndexFromBones_Compat(0) == 0);
    ok = ok && (F0862_RESURRECTION_GetChampionIndexFromBones_Compat(3) == 3);

    /* Verify reincarnation (all rng→stat 0) */
    {
        uint8_t rng[12] = {0,0,0,0,0,0,0,0,0,0,0,0};
        ReincarnationResult_Compat r = F0864_RESURRECTION_ComputeReincarnation_Compat(
            200, 100, 400, 200, 100, 50, rng);
        ok = ok && (r.newMaxHealth == 100);
        ok = ok && (r.newCurrentHealth == 50);
        ok = ok && (r.newMaxStamina == 200);
        ok = ok && (r.newCurrentStamina == 100);
        ok = ok && (r.newMaxMana == 50);
        ok = ok && (r.newCurrentMana == 25);
        ok = ok && (r.statIncrements[0] == 12);
        ok = ok && (r.statIncrements[1] == 0);
    }

    /* Verify Hall portrait route and candidate panel ordering */
    {
        ChampionPortraitClickInput_Compat in;
        CandidateChampionAddResult_Compat add;
        CandidatePanelState_Compat st;
        CandidatePanelResult_Compat pr;
        in.command = DM1_COMMAND_CLICK_IN_DUNGEON_VIEW;
        in.leaderEmptyHanded = 1;
        in.leaderIndex = DM1_CHAMPION_NONE;
        in.frontWallOrnamentHit = 1;
        in.facingAlcove = 0;
        in.frontSquareInBounds = 1;
        in.sensorType = DM1_SENSOR_WALL_CHAMPION_PORTRAIT;
        in.sensorData = 7;
        in.sensorCell = 2;
        in.clickedWallCell = 2;
        in.partyChampionCount = 0;
        add = F0866_RESURRECTION_RouteChampionPortraitClick_Compat(&in);
        ok = ok && (add.triggersCandidateAdd == 1);
        ok = ok && (add.championPortraitIndex == 7);
        ok = ok && (add.candidateChampionOrdinal == 1);
        ok = ok && (add.nextPartyChampionCount == 1);
        st.partyChampionCount = add.nextPartyChampionCount;
        st.candidateChampionOrdinal = add.candidateChampionOrdinal;
        pr = F0867_RESURRECTION_ProcessCandidatePanelCommand_Compat(st, DM1_COMMAND_CANCEL);
        ok = ok && (pr.valid == 1);
        ok = ok && (pr.nextPartyChampionCount == 0);
        pr = F0867_RESURRECTION_ProcessCandidatePanelCommand_Compat(st, DM1_COMMAND_RESURRECT);
        ok = ok && (pr.valid == 1);
        ok = ok && (pr.disablesMirrorSensor == 1);
        ok = ok && (pr.nextPartyChampionCount == 1);
    }

    /* Verify command validation */
    ok = ok && (F0865_RESURRECTION_IsCommandValid_Compat(160, 1) == 1);
    ok = ok && (F0865_RESURRECTION_IsCommandValid_Compat(161, 1) == 1);
    ok = ok && (F0865_RESURRECTION_IsCommandValid_Compat(162, 2) == 1);
    ok = ok && (F0865_RESURRECTION_IsCommandValid_Compat(160, 0) == 0);
    ok = ok && (F0865_RESURRECTION_IsCommandValid_Compat(99, 1) == 0);

    /* Verify F0279 A..P nibble decode and F0278 reset-plan highlights. */
    {
        DecodedChampionValueResult_Compat d =
            F0869_RESURRECTION_DecodeChampionValue_Compat("APJA", 4);
        ok = ok && d.valid && d.value == 0x0F90u && d.consumedCharacterCount == 4;
    }
    {
        ResetDataToStartGameInput_Compat in;
        ResetDataToStartGamePlan_Compat p;
        in.newGame = 0;
        in.leaderHandThing = 0x1234u;
        in.leaderHandIconIndex = 17u;
        in.leaderIndex = 2;
        in.magicCasterChampionIndex = 1;
        in.partyChampionCount = 3;
        p = F0870_RESURRECTION_ResetDataToStartGamePlan_Compat(&in);
        ok = ok && p.callsPutObjectInLeaderHand;
        ok = ok && p.putObjectThing == 0x1234u;
        ok = ok && p.clearAttributesChampionCount == 3u;
        ok = ok && p.callsDrawAllChampionStates;
        ok = ok && p.drawAllChampionStatesMask == DM1_RESET_DIRTY_CHAMPION_MASK;
        ok = ok && p.callsSetLeader && p.setLeaderChampionIndex == 2;
        ok = ok && p.callsSetMagicCasterAndDrawSpellArea &&
                   p.setMagicCasterChampionIndex == 1;
    }

    return ok ? 1u : 0u;
}

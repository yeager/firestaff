"""Verify movement delegation before source-lock gates inspect worker bodies.

The compatibility APIs intentionally bind an empty external leader hand. The
live APIs must forward the supplied G4055 Thing through the same command and
post-move sensor paths; finding old assertions in an unrelated function is not
proof that the public entry point reaches that implementation.
"""
from __future__ import annotations

import re

CORE_WORKER = "dm1_v1_movement_core_process_with_leader_hand"
CORE_LIVE = "DM1_V1_MovementCommandCore_ProcessOneWithLeaderHandPc34Compat"
CORE_COMPAT = "DM1_V1_MovementCommandCore_ProcessOnePc34Compat"
PIPELINE_LIVE = "DM1_V1_MovementPipeline_ProcessOneTickWithLeaderHandPc34Compat"
PIPELINE_COMPAT = "DM1_V1_MovementPipeline_ProcessOneTickPc34Compat"


def function_body(text: str, name: str) -> str:
    # Strip comments so a prototype, citation, or commented-out call cannot
    # satisfy the executable forwarding contract.
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    match = re.search(r"\b(?:static\s+)?int\s+" + re.escape(name) + r"\s*\([^;{}]*\)\s*{", text)
    if not match:
        raise AssertionError(f"missing implemented function {name}")
    start = match.end()
    depth = 1
    for end in range(start, len(text)):
        depth += (text[end] == "{") - (text[end] == "}")
        if depth == 0:
            return text[start:end]
    raise AssertionError(f"unterminated function {name}")


def compact(text: str) -> str:
    return re.sub(r"\s+", "", text)


def require_body(text: str, name: str, expected: str) -> None:
    if compact(function_body(text, name)) != compact(expected):
        raise AssertionError(f"{name}: forwarding body changed; audit delegation and all arguments")


def verify_movement_entrypoints(core: str, pipeline: str) -> None:
    tail = ("disabledMovementTicks, projectileDisabledMovementTicks, "
            "lastProjectileDisabledMovementDirection, currentGameTick, "
            "previousLastPartyMovementTime, footwearIcons, outResult")
    require_body(core, CORE_COMPAT,
                 f"return {CORE_LIVE}(queue, dungeon, things, party, THING_NONE, {tail});")
    require_body(core, CORE_LIVE,
                 f"int valid = {CORE_WORKER}(queue, dungeon, things, party, leaderHandThing, {tail});"
                 "if (valid) SensorEffectList_SuppressRepeatedOnceOnly_Compat("
                 "&outResult->leaveEffects, &outResult->enterEffects); return valid;")
    require_body(pipeline, PIPELINE_COMPAT,
                 f"return {PIPELINE_LIVE}(pipeline, dungeon, things, party, THING_NONE, footwearIcons, outResult);")
    live = compact(function_body(pipeline, PIPELINE_LIVE))
    expected = compact(f"{CORE_LIVE}(&pipeline->commandQueue, dungeon, things, party, leaderHandThing, "
                       "pipeline->disabledMovementTicks, pipeline->projectileDisabledMovementTicks, "
                       "pipeline->lastProjectileDisabledMovementDirection, pipeline->gameTick, "
                       "pipeline->lastPartyMovementTime, footwearIcons, &outResult->core)")
    if expected not in live:
        raise AssertionError("live movement pipeline does not forward all command-core arguments")
    # Check every source/final and turn sensor pass, not just one matching call.
    for owner in (core, function_body(pipeline, PIPELINE_LIVE)):
        calls = re.findall(r"\bF0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat\s*\(([^;{}]*)\)",
                           re.sub(r"/\*.*?\*/|//[^\n]*", "", owner, flags=re.S))
        if not calls:
            raise AssertionError("movement owner has no party sensor passes")
        for call in calls:
            args = [compact(arg) for arg in call.split(",")]
            if len(args) != 10 or args[8] != "leaderHandThing":
                raise AssertionError("movement sensor pass drops or changes the external leader hand")


def verify_sensor_entrypoints(sensor: str) -> None:
    require_body(sensor, "F0718_SENSOR_ProcessPartyEnterLeave_Compat",
                 "return sensor_process_party_enter_leave(dungeon, things, mapIndex, mapX, mapY, "
                 "triggerEvent, 0, NULL, THING_NONE, outList);")
    require_body(sensor, "F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat",
                 "return sensor_process_party_enter_leave(dungeon, things, mapIndex, mapX, mapY, "
                 "triggerEvent, partyOnSquare, party, leaderHandThing, outList);")

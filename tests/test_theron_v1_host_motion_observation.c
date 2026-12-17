#include "m11_game_view.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* When original media is available, compare the M11 bridge with the
 * source queue adapter for a range of held snapshots. The IRQ entry and
 * scratch bytes are controlled unit-test inputs. */
static void check_media_queue(M11_GameViewState *view)
{
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (!path || !*path) continue;
        FILE *f=fopen(path,"rb");
        assert(f && !fseek(f,0,SEEK_END));
        long length=ftell(f);
        assert(length>0 && !fseek(f,0,SEEK_SET));
        uint8_t *track=malloc((size_t)length);
        assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
        fclose(f);
        TheronV1HostIrqQueueSource source={0};
        assert(theron_v1_host_irq_queue_read(track,(size_t)length,variants[i].md5,&source));
        free(track);
        for (unsigned held=0;held<256;++held) {
            TheronV1SceneClock clock={0};
            Theron_V1_CddaSequence sequence={0};
            TheronV1SceneSpriteIrq sprites={0};
            TheronV1SceneJoypadIrq pad={0};
            TheronV1SceneLiveIrq irq={0};
            assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,
                &sprites,&pad,0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
            pad.gate_2e06=1;
            TheronV1SceneClock ec=clock;
            TheronV1SceneSpriteIrq es=sprites;
            TheronV1SceneJoypadIrq ep=pad;
            TheronV1SceneLiveIrq ei=irq;
            ei.clock=&ec; ei.sprites=&es; ei.pad=&ep;
            TheronV1ScenePendingInput p={0}, expected_p={0};
            TheronV1SceneCc88Queue q={.read_2908=2,.write_2909=1,.base_00=0x68};
            TheronV1SceneCc88Queue expected_q=q;
            TheronV1SceneCcbeEntry e={0}, expected_e={0};
            TheronV1HostIrqQueueRoute expected=theron_v1_host_irq_poll_queue(
                &source,&ei,(uint8_t)held,&expected_p,&expected_q,0,true,&expected_e);
            M11_GameView_TheronObserveHostMotion(view,(uint8_t)held,0,1);
            TheronV1HostIrqQueueRoute actual=M11_GameView_TheronPollHostQueue(
                view,&source,&irq,&p,&q,0,true,&e);
            assert(actual==expected && irq.stage==ei.stage);
            assert(!memcmp(&clock,&ec,sizeof clock) && !memcmp(&pad,&ep,sizeof pad));
            assert(!memcmp(&sprites,&es,sizeof sprites) && !memcmp(&p,&expected_p,sizeof p));
            assert(!memcmp(&q,&expected_q,sizeof q) && !memcmp(&e,&expected_e,sizeof e));
        }
        printf("PASS: M11 host queue against original %s\n",variants[i].md5);
    }
}

int main(void)
{
    /* Host UI state only. No game data or source clock is fabricated. */
    M11_GameViewState *view=calloc(1,sizeof *view);
    assert(view);
    view->active=1;
    view->debugMovementTraceEnabled=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
    view->theronState.level_loaded=1;
    view->pointerPositionKnown=1;
    view->pointerX=190;
    view->pointerY=130; /* Turn left panel cell. */
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(view->theronHostMotionSampleValid);
    assert(view->theronHostMotionPad==(THERON_PAD_UP|THERON_PAD_LEFT|THERON_PAD_II));
    view->pointerY=150; /* Step left panel cell. */
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_RIGHT,1,1);
    assert(view->theronHostMotionPad==(THERON_PAD_RIGHT|THERON_PAD_LEFT));
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_II|THERON_PAD_DOWN,0,1);
    assert(view->theronHostMotionPad==(THERON_PAD_II|THERON_PAD_DOWN));
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,0);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->inventoryPanelActive=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->inventoryPanelActive=0;
    view->pointerPositionKnown=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(view->theronHostMotionSampleValid && view->theronHostMotionPad==THERON_PAD_UP);
    /* The test owns IRQ acceptance. The view only supplies the current
     * observation after the source has requested a pad poll. */
    TheronV1SceneLiveIrq irq={0};
    TheronV1SceneClock clock={.timer_28b7=255};
    Theron_V1_CddaSequence sequence={1,2,1};
    TheronV1SceneSpriteIrq sprites={.gate_2922=1};
    TheronV1SceneJoypadIrq pad={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,
        &pad,0x20,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    unsigned pending=irq.stage;
    view->theronHostMotionSampleValid=0;
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(irq.stage==pending && !pad.input_28b8 && clock.timer_28b7==255);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP|THERON_PAD_II,0,1);
    view->pauseReasons=1; /* A context change invalidates even a prior sample. */
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(irq.stage==pending && !pad.input_28b8 && clock.timer_28b7==255);
    view->pauseReasons=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP|THERON_PAD_II,0,1);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_DONE);
    assert(pad.input_28b8==(THERON_PAD_UP|THERON_PAD_II) && !clock.timer_28b7);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,
        &pad,0x20,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    M11_GameView_TheronObserveHostMotion(view,0,0,1);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_DONE);
    assert(!pad.input_28b8 && clock.timer_28b7==1);
    assert(M11_GameView_TheronPollHostPad(NULL,&irq)==THERON_LIVE_IRQ_INVALID);
    /* The queue source is a unit-test token here. The gated DONE route
     * does not read its source tables. No game state is synthesized. */
    TheronV1HostIrqQueueSource source={.ready=true};
    TheronV1ScenePendingInput pending_input={0};
    TheronV1SceneCc88Queue queue={0};
    TheronV1SceneCcbeEntry entry={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,
        &pad,0x20,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    view->pauseReasons=1;
    pending=irq.stage;
    assert(M11_GameView_TheronPollHostQueue(view,&source,&irq,&pending_input,
        &queue,0,true,&entry)==THERON_HOST_QUEUE_INVALID);
    assert(irq.stage==pending && !pad.input_28b8);
    view->pauseReasons=0;
    assert(M11_GameView_TheronPollHostQueue(view,&source,&irq,&pending_input,
        &queue,0,true,&entry)==THERON_HOST_QUEUE_DONE);
    assert(pad.input_28b8==THERON_PAD_UP && clock.timer_28b7==2);
    assert(M11_GameView_TheronPollHostQueue(NULL,&source,&irq,&pending_input,
        &queue,0,true,&entry)==THERON_HOST_QUEUE_INVALID);
    check_media_queue(view);
    free(view);
    return 0;
}

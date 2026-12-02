#include <kf/lib/null.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/player.h>
#include <kf/lib/audio.h>
#include <kf/lib/math.h>
#include <psyq/audio.h>
#include <psyq/kernel.h>
extern "C" {
#include <LIBSPU.H>
}

enum {
    AUDIO_VAB_TRANSFER_MORE_DATA = -2
};

void audio_vab_stream_callback(CdRequest *request)
{
    AudioVabSlot *vab_slot;

    switch (request->payload.vab.phase) {
    case CD_VAB_PHASE_HEAD:
        vab_slot = &sound_status.vab_slots[request->payload.vab.slot_index];
        if (cd_sectors_corrupt(
                (u32 *)request->payload.vab.stream_slot->buffer,
                request->sector_count)) {
            request->phase = CD_REQUEST_PHASE_SEEK;
            CdSeekP(&request->initial_location);
            return;
        }
        if (vab_slot->vab_id != AUDIO_VAB_ID_NONE) {
            SsVabClose(vab_slot->vab_id);
        }
        vab_slot->vab_id = SsVabOpenHead(
            request->payload.vab.stream_slot->buffer, -1);
        if (vab_slot->vab_id == AUDIO_VAB_ID_NONE) {
            cd_request_advance(request);
            return;
        }
        cd_location_add(&request->location, request->sector_count, &request->location);
        request->payload.vab.phase = CD_VAB_PHASE_BODY_READ;
        request->phase = CD_REQUEST_PHASE_SEEK;
        request->destination = (u_long *)cdrom_ctl.stream_work_buffer;
        request->sector_count = CD_VAB_BODY_CHUNK_SECTORS;
        CdSeekP(&request->location);
        break;
    case CD_VAB_PHASE_BODY_READ:
        request->payload.vab.phase = CD_VAB_PHASE_BODY_READY;
        break;
    default:
        break;
    }
}

void cd_request_service_vab(void)
{
    CdRequest *request;
    AudioVabSlot *vab_slot;
    CdlLOC *location;
    s16 transfer_result;

    EnterCriticalSection();
    request = cdrom_ctl.state.current;
    if (request->kind == CD_REQUEST_VAB_READ &&
        request->payload.vab.phase == CD_VAB_PHASE_BODY_READY) {
        ExitCriticalSection();
        location = &request->location;
        vab_slot = &sound_status.vab_slots[request->payload.vab.slot_index];
        for (;;) {
            transfer_result = SsVabTransBodyPartly((u8 *)request->destination,
                CD_VAB_BODY_CHUNK_BYTES, vab_slot->vab_id);
            if (transfer_result == -1) {
                SsVabClose(vab_slot->vab_id);
                cd_request_advance(request);
                continue;
            }
            if (transfer_result == AUDIO_VAB_TRANSFER_MORE_DATA) {
                request->phase = CD_REQUEST_PHASE_SEEK;
                request->payload.vab.phase = CD_VAB_PHASE_BODY_READ;
                cd_location_add(location, request->sector_count, location);
                CdSeekP(location);
                SsVabTransCompleted(SS_WAIT_COMPLETED);
                return;
            } else if (transfer_result == vab_slot->vab_id) {
                cd_request_advance(request);
                SsVabTransCompleted(SS_WAIT_COMPLETED);
                request->payload.vab.stream_slot->state =
                    AUDIO_VAB_STREAM_IN_USE;
                request->sector_count = 0;
            }
            return;
        }
    } else {
        ExitCriticalSection();
    }
}

AudioVabStreamSlot *audio_acquire_vab_stream_slot(void)
{
    AudioVabStreamSlot *stream_slot;
    AudioVabSlot *vab_slot;
    s32 index;

    stream_slot = sound_status.vab_stream_slots;
    index = AUDIO_VAB_STREAM_POOL_COUNT - 1;
    do {
        if (stream_slot->state == AUDIO_VAB_STREAM_FREE) {
            return stream_slot;
        }
        index--;
        stream_slot++;
    } while (index != -1);

    stream_slot = sound_status.vab_stream_slots;
    index = AUDIO_VAB_STREAM_POOL_COUNT - 1;
    do {
        if (stream_slot->state == AUDIO_VAB_STREAM_RECLAIMABLE) {
            vab_slot = sound_status.vab_slots;
            index = AUDIO_VAB_SLOT_COUNT - 1;
            do {
                if (vab_slot->vab_id != AUDIO_VAB_ID_NONE && vab_slot->stream_slot == stream_slot) {
                    SsVabClose(vab_slot->vab_id);
                    vab_slot->vab_id = AUDIO_VAB_ID_NONE;
                    vab_slot->stream_slot = NULL;
                    break;
                }
                index--;
                vab_slot++;
            } while (index != -1);
            stream_slot->state = AUDIO_VAB_STREAM_FREE;
            return stream_slot;
        }
        index--;
        stream_slot++;
    } while (index != -1);
    return NULL;
}

void audio_queue_vab_stream(s32 archive_slot, s32 archive_entry, s32 vab_slot_index)
{
    AudioVabSlot *vab_slot;
    AudioVabStreamSlot *stream_slot;
    CdRequest *request;

    vab_slot = &sound_status.vab_slots[vab_slot_index];
    switch (vab_slot_index) {
    case AUDIO_MAIN_VAB_SLOT:
        stream_slot = &sound_status.vab_stream_slots[AUDIO_VAB_STREAM_SLOT_FOR_VAB_0];
        break;
    case AUDIO_SEQUENCE_VAB_SLOT:
        stream_slot = &sound_status.vab_stream_slots[AUDIO_VAB_STREAM_SLOT_FOR_VAB_1];
        break;
    default:
        stream_slot = audio_acquire_vab_stream_slot();
        if (stream_slot == NULL) {
            return;
        }
        vab_slot->vab_id = AUDIO_VAB_ID_STREAM_PENDING;
        break;
    }
    vab_slot->stream_slot = stream_slot;
    stream_slot->state = AUDIO_VAB_STREAM_LOADING;
    request = cdrom_ctl.state.tail;
    cd_request_wait_done(request);
    request->payload.vab.phase = CD_VAB_PHASE_HEAD;
    request->payload.vab.stream_slot = stream_slot;
    request->payload.vab.slot_index = vab_slot_index;
    cd_archive_queue_stream_read(
        archive_slot, archive_entry * 2, (u_long *)stream_slot->buffer,
        audio_vab_stream_callback);
}


// ================================================================================
// TG: @imguisource_bot | @ImGui_Source_FIXNEY | @il2cpp_src
// ================================================================================

#pragma once
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "hitsounds_data.h"

namespace hitsounds {
static SLObjectItf engineObject = nullptr;
static SLEngineItf engine = nullptr;
static SLObjectItf mixObject = nullptr;
static SLObjectItf playerObject = nullptr;
static SLPlayItf playItf = nullptr;
static SLAndroidSimpleBufferQueueItf queueItf = nullptr;
static unsigned char pcm[90000];
static int16_t synthbuf[12000];
static bool init() {
    if (engine) return true;
    if (slCreateEngine(&engineObject, 0, nullptr, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) return false;
    if ((*engineObject)->Realize(engineObject, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) return false;
    if ((*engineObject)->GetInterface(engineObject, SL_IID_ENGINE, &engine) != SL_RESULT_SUCCESS) return false;
    if ((*engine)->CreateOutputMix(engine, &mixObject, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) return false;
    if ((*mixObject)->Realize(mixObject, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) return false;
    return true;
}
// 16-bit mono 44.1 kHz PCM straight into a one-slot buffer queue.
static void play_pcm(const unsigned char* data, unsigned int len) {
    if (!data || len < 2 || !init()) return;
    if (playerObject) { (*playerObject)->Destroy(playerObject); playerObject=nullptr; playItf=nullptr; queueItf=nullptr; }
    SLDataLocator_AndroidSimpleBufferQueue locBufq = {SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, 1};
    SLDataFormat_PCM format = {SL_DATAFORMAT_PCM, 1, SL_SAMPLINGRATE_44_1, SL_PCMSAMPLEFORMAT_FIXED_16, SL_PCMSAMPLEFORMAT_FIXED_16, SL_SPEAKER_FRONT_CENTER, SL_BYTEORDER_LITTLEENDIAN};
    SLDataSource audioSrc = {&locBufq, &format};
    SLDataLocator_OutputMix locOut = {SL_DATALOCATOR_OUTPUTMIX, mixObject};
    SLDataSink audioSnk = {&locOut, nullptr};
    const SLInterfaceID ids[] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE}; const SLboolean req[] = {SL_BOOLEAN_TRUE};
    if ((*engine)->CreateAudioPlayer(engine, &playerObject, &audioSrc, &audioSnk, 1, ids, req) != SL_RESULT_SUCCESS) { playerObject=nullptr; return; }
    if ((*playerObject)->Realize(playerObject, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) { (*playerObject)->Destroy(playerObject); playerObject=nullptr; return; }
    (*playerObject)->GetInterface(playerObject, SL_IID_PLAY, &playItf);
    (*playerObject)->GetInterface(playerObject, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &queueItf);
    if (playItf && queueItf) { (*playItf)->SetPlayState(playItf, SL_PLAYSTATE_STOPPED); (*queueItf)->Clear(queueItf); (*queueItf)->Enqueue(queueItf, data, len); (*playItf)->SetPlayState(playItf, SL_PLAYSTATE_PLAYING); }
}
static void play(const unsigned char* wav, unsigned int size) {
    if (!wav || size < 44 || !init()) return;
    // Locate the WAV data chunk instead of assuming a fixed 44-byte header.
    unsigned int off = 12, dataOff = 0, dataLen = 0;
    while (off + 8 <= size) {
        uint32_t len = (uint32_t)wav[off+4] | ((uint32_t)wav[off+5]<<8) | ((uint32_t)wav[off+6]<<16) | ((uint32_t)wav[off+7]<<24);
        if (!memcmp(wav+off, "data", 4)) { dataOff = off + 8; dataLen = len; break; }
        if (len > size - off - 8) break;
        off += 8 + len + (len & 1u);
    }
    if (!dataOff || !dataLen || dataOff + dataLen > size || dataLen > sizeof(pcm)) return;
    // Supplied assets are PCM WAV; copy sample bytes to a stable queue buffer.
    memcpy(pcm, wav + dataOff, dataLen);
    play_pcm(pcm, dataLen);
}
// Synthesised alternatives for the selectors whose embedded samples are MP3
// streams (OpenSL ES buffer-queue PCM cannot decode those): 1=Bell, 2=Pop,
// 3=Click. Type 0 is the original hit.wav sample.
static void synth(int type) {
    const int rate = 44100;
    const float tau = 6.2831853f;
    int n = type == 1 ? rate * 22 / 100 : type == 2 ? rate * 9 / 100 : rate * 4 / 100;
    n = std::min(n, (int)(sizeof(synthbuf) / sizeof(synthbuf[0])));
    float phase = 0.f;
    for (int i = 0; i < n; ++i) {
        const float tt = (float)i / (float)rate;
        float s = 0.f;
        if (type == 1) {
            const float env = std::exp(-tt * 13.f);
            s = (std::sin(tau * 880.f * tt) * .72f + std::sin(tau * 1320.f * tt) * .28f) * env;
        } else if (type == 2) {
            const float fr = 320.f - 230.f * (tt / .09f);
            phase += tau * fr / (float)rate;
            s = std::sin(phase) * std::exp(-tt * 42.f);
        } else {
            const float env = std::exp(-tt * 95.f);
            s = (std::sin(tau * 1800.f * tt) * .8f + std::sin(tau * 2600.f * tt) * .2f) * env;
        }
        synthbuf[i] = (int16_t)(std::clamp(s, -1.f, 1.f) * 26000.f);
    }
    play_pcm(reinterpret_cast<const unsigned char*>(synthbuf), (unsigned int)(n * 2));
}
inline void on_hit(int type) {
    if (type >= 1 && type <= 3) { synth(type); return; }
    play(g_snd_hit_data, g_snd_hit_size);
}
} // namespace hitsounds

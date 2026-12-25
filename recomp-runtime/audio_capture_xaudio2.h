#ifndef DOAXBV_RECOMP_AUDIO_CAPTURE_XAUDIO2_H
#define DOAXBV_RECOMP_AUDIO_CAPTURE_XAUDIO2_H

// Include after xaudio2.h.

/* Feeds the mastering voice's final mix to audio_capture.h while a video
   records. Without it, which it logs, videos are silent. */
void recomp_audio_capture_attach(IXAudio2MasteringVoice *master);

#endif

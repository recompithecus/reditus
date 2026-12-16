// Audio options: music volume, sound effect volume (MusicVolume, SfxVolume, 0-100) and
// Mono.
//
// The game's sound driver (smw_spc_player.c) plays music on all eight DSP voices and
// takes a voice over while a sound effect plays on it: port 0's effects use voice 4,
// port 3's voice 6 and port 1's (the jump) voice 7. A port's value stays set while its
// effect plays and goes to 0 when it ends (Sfx0/Sfx3_TurnOffChannel), so before each
// block of samples the voices of the ports that play now get the effect volume and the
// rest the music volume (Dsp.voiceGain, a frontend gain the DSP's state does not hold).
// Fanfares and jingles are music. At 100/100 every gain is 256 and the DSP's output is
// unchanged; Mono then averages left and right.
#include "smw_qol.h"
#include "smw_spc_player.h"
#include "snes/dsp.h"

enum { kSfxPorts = 3 };
static const uint8 kSfxPort[kSfxPorts] = { 0, 3, 1 };
static const uint8 kSfxVoice[kSfxPorts] = { 4, 6, 7 };

void SmwQolAudio_BeforeSamples(SpcPlayer *p) {
  uint16 music = Qol_VolumeGain(g_qol.music_volume), sfx = Qol_VolumeGain(g_qol.sfx_volume);
  for (int i = 0; i < 8; i++)
    p->dsp->voiceGain[i] = music;
  for (int i = 0; i < kSfxPorts; i++)
    if (p->port_to_snes[kSfxPort[i]])
      p->dsp->voiceGain[kSfxVoice[i]] = sfx;
}

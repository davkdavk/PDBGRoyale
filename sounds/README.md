# The guns' sounds

Real recordings, from **Snake's Authentic Gun Sounds** and **Snake's SECOND Authentic Gun Sounds** by SnakeF8
(F8 Studios): https://f8studios.itch.io/snakes-authentic-gun-sounds and
https://f8studios.itch.io/snakes-second-authentic-gun-sounds-pack. Free; "all sounds can be used commercially, and
credit is not needed": credited here as thanks. Made for Soldiers' Descent (https://f8studios.itch.io/soldiers-descent).

In the game (2.9.9.30): `src/sounds_guns.h`, made by `tools/sounds/fcf_gunsounds.py` from the two unzipped packs
(needs numpy and scipy), and played by `src/gunsfx.h`. Each sound is cut to its start, capped with a fade, mixed down
to mono, levelled, resampled to 32 kHz and squeezed to 4-bit IMA ADPCM (about 250 KB in all):

| In the game | From the packs |
|---|---|
| AK (rifle) | 7.62x39 Single; AK Reload Part 1 / Part 2; AK Rack as it comes up |
| Sniper | 7.62x54R Single with the Mosin Bolt Cycle after it; .308 Magazine Part 1 / Part 2; the bolt as it comes up |
| Pistol | 9mm Single; 9mm Pistol Reload 1 / 2; 9mm Pistol Rack as it comes up |
| SMG | 9mm Single Isolated (dry), a touch higher; the AK's reload |
| Shotgun | 20 Gauge Single with the pump (Pump Reload Full Fast) after it; Pump Shell Load per reload |
| Launcher | 20 Gauge Single Isolated, slowed and lowered, with a made whoosh |
| An empty gun | 9mm Pistol Dry Fire |

Fists (a thud) and a grenade's pin are still made in `gunsfx.h`.

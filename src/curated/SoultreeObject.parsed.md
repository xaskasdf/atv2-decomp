
## 001a0130 (u8, 2368 B) - emitter update: variante queue-list
 - Si DAT_00404fa8!=0 y e->0x260!=0 usa FUN_0019f580 (nueva via); sino via vieja FUN_0019a680 + spawn inline.
 - misma logica de spawn que 001d020 pero escribe en cola de pivotes (e+0x70->0x128/0x130 contador, lista ptr 0x138).
 - close-range kill (cRam00461254/fRam00497bb8 radio 20) reusado igual.
 - return 1 siempre (LAB_001a0a48).

## ParticleEmitter_internal_0019ad90 (1880 B) - emitter deserialize desde buf
 - Lee campos etiquetados (0x421620..0x4218c0): dir/particles-per-sec (0x17c), velocidad (0x180), life (0x188->x rate 0x17c), bbox spawn (0x4216a8->0x60), emissive-mode 0x1dc (0/1/2/3 con timing 0x1e0-0x1f8), spread-box 0x210 (def 108..128), feature-flags bitmask en 0x19c desde 8 bools del buf (0x4217e8..0x421840), life-fade 0x1c0 + inv 0x1c4, tag-kill-list 0x1cc (alloc n*4 en 0x4218c0, ids base-1).
 - emissive-mode 2: inicial random entre min/max; mode 1/3: valor fijo + bit0 de 0x1d8 off.

## ParticleEmitter_internal_0019b550 (628 B) - emitter copy desde otro
 - copia bruta de todos los campos (0x30..0x21c, bits 0/1/2/3 de 0x1d8 individuales), luego re-alloc propia tag-kill-list (0x1c8) y copia ids.

# ORRERY (../../orrery, taken unchanged by take.sh): module.cfg's sources, and its flags for this chip in orrery_port.h
set(O ../../orrery)
idf_component_register(
    SRCS orrery_module.c ${O}/module/band.c ${O}/module/seq.c
         ${O}/instruments/electronic_fx.c ${O}/instruments/ensemble.c ${O}/instruments/harmonic.c
         ${O}/instruments/synthex.c ${O}/instruments/synthex_synth.c ${O}/instruments/synthex_voice.c
         ${O}/instruments/arp.c ${O}/instruments/eminent.c ${O}/instruments/minipops.c
         ${O}/core/session.c ${O}/core/commands.c ${O}/core/mixer.c ${O}/core/effect.c ${O}/core/router.c
         ${O}/core/instrument.c ${O}/core/transport.c
         ${O}/effects/filter.c ${O}/effects/phaser.c ${O}/effects/echo.c ${O}/effects/reverb.c ${O}/effects/registry.c
         ${O}/engines/ens_engine.c ${O}/engines/arp_engine.c ${O}/engines/em_engine.c ${O}/engines/mp_engine.c
    INCLUDE_DIRS ${O}/dock
    PRIV_INCLUDE_DIRS . ${O} ${O}/engines)
# -fno-aggressive-loop-optimizations: GCC 14 takes "k < 4 ? &song[12 + k] : &div[k - 4]" (orrery.c, seq_sanitize) for an
# index past song[] and may then end the loop at four of its eight turns
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -std=gnu11 -include orrery_port.h
    -fno-aggressive-loop-optimizations -fno-strict-aliasing -fwrapv
    -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -Wno-missing-field-initializers)

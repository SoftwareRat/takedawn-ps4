/*
 * recomp_ps4_stub.c - Verification stub for PS4 builds without generated XBE code.
 *
 * Takedawn does not ship recompiled game code (src/game/recomp/gen/recomp_*.c
 * is generated from the user's legally obtained Burnout 3 default.xbe via
 * ./regen.sh). When BO3_PS4_STUB_XBE=ON, this file supplies weak stubs for the
 * lifted function symbols referenced by Takedawn's game hooks so the entire
 * PS4 runtime + Piglet GLES2 + DualShock 4 + packaging pipeline can be linked
 * and verified end-to-end.
 */
#include <stdio.h>
#include <stdint.h>

typedef void (*recomp_func_t)(void);

int recomp_dispatch_init(void) { return 0; }
recomp_func_t recomp_lookup(uint32_t xbox_va) { (void)xbox_va; return NULL; }

void xbe_entry_point(void)
{
    fprintf(stderr,
            "[Takedawn PS4] Built with BO3_PS4_STUB_XBE=ON (no default.xbe lifted).\n"
            "Run ./regen.sh with your legally obtained Burnout 3 default.xbe and\n"
            "rebuild with tools/ps4/build-ps4.sh to produce the playable PS4 PKG.\n");
}

#define STUB_FN(name) void name(void) {}
STUB_FN(sub_000146E0) STUB_FN(sub_000165F0_gen) STUB_FN(sub_00017790) STUB_FN(sub_00017810)
STUB_FN(sub_0001BE60) STUB_FN(sub_000303D0_gen) STUB_FN(sub_000367C0_gen) STUB_FN(sub_00038200_gen)
STUB_FN(sub_0003FA20_gen) STUB_FN(sub_000535E0_gen) STUB_FN(sub_0006DE50_gen) STUB_FN(sub_0006EEE0_gen)
STUB_FN(sub_00075DB0) STUB_FN(sub_00085170) STUB_FN(sub_00098050_gen) STUB_FN(sub_000995F0_gen)
STUB_FN(sub_0009AC40) STUB_FN(sub_000A05B0_gen) STUB_FN(sub_000A0BF0_gen) STUB_FN(sub_000A1560_gen)
STUB_FN(sub_000A3AA0) STUB_FN(sub_000A4900_gen) STUB_FN(sub_000A6140) STUB_FN(sub_000A9A90_gen)
STUB_FN(sub_000C9240_gen) STUB_FN(sub_000CA090_gen) STUB_FN(sub_000CAD00_gen) STUB_FN(sub_000CAD90)
STUB_FN(sub_000CBE40_gen) STUB_FN(sub_000CCC90) STUB_FN(sub_000CCF00_gen) STUB_FN(sub_000CD0A0)
STUB_FN(sub_000CD2A0) STUB_FN(sub_000F31E0_gen) STUB_FN(sub_000FC9F0) STUB_FN(sub_000FD660_gen)
STUB_FN(sub_00111680_gen) STUB_FN(sub_0013EF40_gen) STUB_FN(sub_00141010) STUB_FN(sub_00141440)
STUB_FN(sub_001537C0_gen) STUB_FN(sub_00155420_gen) STUB_FN(sub_00167940_gen) STUB_FN(sub_00179760)
STUB_FN(sub_00182920) STUB_FN(sub_001834E0) STUB_FN(sub_00188750_gen) STUB_FN(sub_001B99D0)
STUB_FN(sub_001BAF70) STUB_FN(sub_001BB1E0) STUB_FN(sub_001BC090) STUB_FN(sub_001BC150)
STUB_FN(sub_001BD8F0) STUB_FN(sub_001C1A60_gen) STUB_FN(sub_001C59A0_gen) STUB_FN(sub_001C6850)
STUB_FN(sub_001CA530_gen) STUB_FN(sub_001D0554_gen) STUB_FN(sub_001D1953) STUB_FN(sub_001D2879)
STUB_FN(sub_001D2919) STUB_FN(sub_001DD280_gen) STUB_FN(sub_001E15E0_gen) STUB_FN(sub_001F65A0_gen)
STUB_FN(sub_0020F9AE_gen) STUB_FN(sub_00216460) STUB_FN(sub_002FAAEF_gen) STUB_FN(sub_0030211F_gen)
STUB_FN(sub_0031AA80_gen) STUB_FN(sub_0031AA8B_gen) STUB_FN(sub_0031AA96_gen) STUB_FN(sub_0031AAA1_gen)
STUB_FN(sub_0031AAB0_gen) STUB_FN(sub_0031AABB_gen) STUB_FN(sub_0031AAC6_gen) STUB_FN(sub_0031AAD1_gen)
STUB_FN(sub_0031AADC_gen) STUB_FN(sub_0031AAE7_gen) STUB_FN(sub_0031AB0B_gen) STUB_FN(sub_0031AB16_gen)
STUB_FN(sub_0031AB43_gen) STUB_FN(sub_0031AB4E_gen) STUB_FN(sub_0031AB59_gen) STUB_FN(sub_0031AB64_gen)
STUB_FN(sub_0031AB6F_gen) STUB_FN(sub_0031AB7A_gen) STUB_FN(sub_0031AB85_gen) STUB_FN(sub_0031AB90_gen)
STUB_FN(sub_0031ABB1_gen) STUB_FN(sub_0031ABD2_gen) STUB_FN(sub_0031ABDD_gen) STUB_FN(sub_0031ABE8_gen)
STUB_FN(sub_0031ABF3_gen) STUB_FN(sub_0031ABFE_gen) STUB_FN(sub_0031AC0D_gen) STUB_FN(sub_0031AF83_gen)
STUB_FN(sub_0031B080_gen) STUB_FN(sub_003392A9_gen) STUB_FN(sub_003392B4_gen) STUB_FN(sub_003392BF_gen)
STUB_FN(sub_003392D6_gen) STUB_FN(sub_003392ED_gen) STUB_FN(sub_003392F8_gen) STUB_FN(sub_00339307_gen)
STUB_FN(sub_00339323_gen) STUB_FN(sub_0033932E_gen) STUB_FN(sub_00339339_gen) STUB_FN(sub_00339344_gen)
STUB_FN(sub_0033934F_gen) STUB_FN(sub_0033935A_gen) STUB_FN(sub_00339365_gen) STUB_FN(sub_00339374_gen)
STUB_FN(sub_0033937F_gen) STUB_FN(sub_0033938A_gen) STUB_FN(sub_00339395_gen) STUB_FN(sub_003393A0_gen)
STUB_FN(sub_003393AB_gen) STUB_FN(sub_003393BA_gen) STUB_FN(sub_003393C9_gen) STUB_FN(sub_003393D4_gen)
STUB_FN(sub_003393DF_gen) STUB_FN(sub_003393EE_gen) STUB_FN(sub_003393FD_gen) STUB_FN(sub_00339408_gen)
STUB_FN(sub_00339417_gen) STUB_FN(sub_00339426_gen) STUB_FN(sub_003394FB_gen) STUB_FN(sub_00339506_gen)
STUB_FN(sub_00339511_gen) STUB_FN(sub_00339722_gen) STUB_FN(sub_00339739_gen) STUB_FN(sub_00339827_gen)
STUB_FN(sub_0034CBF0) STUB_FN(sub_00350DB0_gen)

"""SHAMPLE -- FUNC + REC3 prints the main output to the card, bar to bar. By Robbie.

FUNC + REC3 arms a recording of MAIN that starts on the next bar's first step (or with PLAY, when the
sequencer is stopped); FUNC + REC3 again stops it at the next bar; FUNC + REC3 while it waits cancels
it. Each take is <set>/AUDIO/SHAMPLE/SHAMPLE YYMMDD-HHMM.wav (24-bit, 44.1 kHz stereo; a second take
in one minute adds -2, -3 ...), with an .ot beside it carrying the tempo, so it drops into a Flex
or Static machine in time.

It rides STEM REC (octabam's stems module): for the take, STEM REC records MAIN alone at 24 bits
into SHAMPLE's folder (the stems patch in this repo adds the folder, the name and the hold for the
bar), then gets its own sources back. Two detours on the panel's key dispatch (press 0x4003191c, release 0x400317ec) take REC3
(code 0x36 on the MKII panel) while FUNC is held; REC3 alone is stock. Stock's FUNC + REC3 (the
recordings menu) moves to FUNC + REC1 or REC2, which open it too.
"""
from remix.schema import Category, Detour, Evidence, Kind, Level, Linked, Module

H = bytes.fromhex

MODULE = Module(
    name="shample", key="SHAMPLE", kind=Kind.CF_PATCH,
    category=Category.UTILITIES, author="Robbie", author_url="https://github.com/ClaidArremer",
    evidence=(Evidence(Level.EMULATOR),),
    doc="FUNC + REC3: the main output to the card from the next bar to the bar after FUNC + REC3 again, "
        "as AUDIO/SHAMPLE/SHAMPLE YYMMDD-HHMM.wav (with STEM REC).",
    linked=(Linked("shp", "modules/shample/shample_unit.s", cpu="5475", dram=True),),
    detours=(
        Detour(0x4003191C, H("2f042f024e90"), "shp", "shp_press",
               "the panel's key press dispatch: FUNC + REC3 is SHAMPLE's"),
        Detour(0x400317EC, H("42a72f024e90"), "shp", "shp_release",
               "the panel's key release dispatch: the release of SHAMPLE's REC3"),
    ),
    requires=("STEM REC",),
)

"""shample-alone: SHAMPLE on the stock Octatrack: FUNC + REC3 records MAIN from bar to bar to AUDIO/SHAMPLE."""

from remix.schema import Evidence, Level, Remix
from remix import stock

REMIX = Remix(
    name="shample-alone",
    family="mods", evidence=(Evidence(Level.EMULATOR),),
    doc="SHAMPLE on the stock Octatrack: FUNC + REC3 records MAIN from bar to bar to AUDIO/SHAMPLE.",
    modules=("SHAMPLE", "STEM REC", "MEMORY", "FRAME GUARD",
             *stock.EFFECTS),
    fallback="NONE",
)

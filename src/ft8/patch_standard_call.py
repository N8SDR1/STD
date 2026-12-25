# Copy MSHV's decoderpom.cpp into the object folder with one change.
# isStandardCall() keeps its last call and answer in static variables. STD
# decodes on one thread and builds messages on another, so two threads could
# write those at the same time. The copy looks each call up afresh.
# The MSHV source file itself is not changed.
import pathlib
import sys

src = pathlib.Path(sys.argv[1])
out = pathlib.Path(sys.argv[2])
text = src.read_text(encoding="latin-1").replace("\r\n", "\n")
swaps = [
    ("\tstatic bool s_res = true;\n\tstatic QString ws = \"_NO_CALL_\";\n", "\tbool s_res = true;\n"),
    ("\tif (ws==w0) return s_res;\n\tws = w0;\n", ""),
]
for old, new in swaps:
    if text.count(old) != 1:
        sys.exit("isStandardCall() is not as expected in " + str(src))
    text = text.replace(old, new)
out.write_text(text, encoding="latin-1", newline="\n")
print("patched", out)

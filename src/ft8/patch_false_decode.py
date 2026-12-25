# Copy MSHV's decoderft8.cpp into the object folder with one change.
# MSHV 2.76.8 throws a weak message away when it looks like noise that
# happened to pass the check. It judges each message alone, so a real station
# that was already heard could lose one. The copy keeps the message when the
# station sending it was heard before in this session. Random text does not
# hit a call that was heard. knownSender() is in decoderms_ft8.h.
# The MSHV source file itself is not changed.
import pathlib
import sys

src = pathlib.Path(sys.argv[1])
out = pathlib.Path(sys.argv[2])
text = src.read_text(encoding="latin-1").replace("\r\n", "\n")
call = "        false_dec = isFalseDecode(message,(int)xsnr,qual,nharderrors,nsync,iaptype);\n"
if text.count(call) != 1:
    sys.exit("the isFalseDecode() call was not found once in " + str(src))
text = text.replace(
    call,
    call
    + "        if (false_dec>0 && knownSender(message)) false_dec = 0; // STD\n"
    + "        if (false_dec==0) noteSender(message); // STD\n",
)
out.write_text(text, encoding="latin-1", newline="\n")
print("patched", out)

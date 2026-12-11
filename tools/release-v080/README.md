# LOTUS 39 v0.8.0 local reconstruction kit

No original recordings are included. Do not flash template/firmware.fwsc: it is a silent build template, not the finished firmware.

Requires Python 3 and your authorized reference bank.bin (416724 bytes).
From the extracted folder:

    python assemble_v080.py /path/to/bank.bin LOTUS39_v0.8.0_original.fwsc

The assembler verifies the exact compiled template and final SHA-256. It will not produce a file if any check fails. It does not communicate with the device. For other authorized recordings, use the source repository's local build procedure instead.

After reconstruction, use https://kosshii01.github.io/lotus39/install/ and select the finished FWSC, not the template. The project owner reports actual device operation confirmed; compatibility across every hardware variant has not been established.

Source: https://github.com/kosshii01/lotus39/tree/v0.8.0
Foma revision: 885100f027356014b42a1d9c7d9902eb3ac41801
Upstream notices apply. The source archive and upstream Foma source contain the corresponding build code.

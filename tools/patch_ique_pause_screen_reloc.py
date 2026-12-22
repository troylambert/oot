#!/usr/bin/env python3
#
#   Patches pause screen bss size in relocations for matching builds.
#

import sys

with open(sys.argv[1], "r+") as reloc_sfile:
    contents = reloc_sfile.read()
    contents = contents.replace(".word _ovl_pause_screenSegmentBssSize\n", ".word 0x10\n")
    reloc_sfile.seek(0)
    reloc_sfile.write(contents)
    reloc_sfile.truncate()

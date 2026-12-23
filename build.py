"""Run with devkitARM/bin and devkitPro/tools/bin on PATH."""
import subprocess as sp
import sys
from pathlib import Path
sp.check_call([sys.executable,'art.py'])
sp.check_call(['arm-none-eabi-gcc','-Wall','-O2','-mthumb','-mcpu=arm7tdmi','-specs=gba.specs','main.c','-o','opal.elf'])
sp.check_call(['arm-none-eabi-objcopy','-O','binary','opal.elf','Opal.gba'])
sp.check_call(['gbafix','Opal.gba','-tOPAL','-cOPAE','-m01','-p'])
rom=Path('Opal.gba').read_bytes()
assert len(rom)<=32*1024*1024 and b'SRAM_V113' in rom
assert (sum(rom[160:190])+25)%256==0

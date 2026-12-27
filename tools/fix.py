# completa l'intestazione della ROM (somma di controllo) e arrotonda la dimensione a 64 KB
import sys
b=bytearray(open(sys.argv[1],'rb').read()); b[0xBD]=(-(0x19+sum(b[0xA0:0xBD])))&255; b+=b'\xff'*(-len(b)%0x10000); open(sys.argv[1],'wb').write(b)

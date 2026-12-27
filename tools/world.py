# Giro del mondo: continente di ogni luogo (campo "world" del JSON) e password. Usato da level.py e art.py.
CONT=['ASIA','AFRICA','EUROPE','AMERICAS','OCEANIA']
CONT_OF=lambda w:0 if w<=6 else 1 if w==7 else 2 if w<=13 else 3 if w<=16 else 4
LETTERS='AELPST'                            # le sole lettere usate dalle password
PASS=['STEPS','PASTA','STATE','LEAPS','SPLAT']   # Africa, Europe, Americas, Oceania, scena finale
FINAL=('LAST STOP','GRAND FINALE')
P_MENU,P_HOW,P_INFO,P_PASS,P_CARD=17,18,19,20,21 # sfondi dopo i 17 luoghi
assert len(set(PASS))==5 and all(len(p)==5 and set(p)<=set(LETTERS) for p in PASS)

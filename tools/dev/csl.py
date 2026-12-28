"""csl.py SLIDE_HEX addr ... : csym.py with the slide of the shared cache itself"""
import sys
src=open('csym.py').read().replace("sl=int(sys.argv[1],16)-[a for a,p in L if p.endswith('/libSystem.B.dylib')][0]","sl=int(sys.argv[1],16)")
exec(src)

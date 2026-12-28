"""python3 tools/kbd.py START END [calls]: a piece of keybagd's disassembly, numbers in hex"""
import sys,re
a,b=int(sys.argv[1],16),int(sys.argv[2],16)
S={int(l.split(' ',1)[0],16):l.split(' ',1)[1].strip() for l in open('kb/strs.txt') if ' ' in l}
for l in open('kb/dis.txt'):
    p=l.rstrip('\n').split('\t')
    if len(p)<3 or not re.fullmatch('[0-9a-f]{8}',p[0]):continue
    v=int(p[0],16)
    if a<=v<b and p[2] not in('nop','movt','movw') and (len(sys.argv)<4 or re.match('b|cb|cmp',p[2])):print('%x %s %s'%(v,' '.join(p[2:])[:80],'"%s"'%S[v][:70] if v in S else ''))

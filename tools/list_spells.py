# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

# Lists every spell taught by a book and whether VATS takes it (the rule of Game::HeldSpell).
import struct,zlib,os,glob,collections
D=r'C:\Program Files (x86)\Steam\steamapps\common\Skyrim Special Edition\Data'
order=['Skyrim.esm','Update.esm','Dawnguard.esm','HearthFires.esm','Dragonborn.esm']
order+=sorted(os.path.basename(f) for f in glob.glob(D+r'\cc*.es[mlp]'))
rec={k:{} for k in (b'PROJ',b'MGEF',b'SPEL',b'BOOK')}
def load(fn):
    b=open(os.path.join(D,fn),'rb').read(); h=struct.unpack_from('<I',b,4)[0]; masters=[]; o=24
    while o<24+h:
        t=b[o:o+4]; l=struct.unpack_from('<H',b,o+4)[0]
        if t==b'MAST': masters.append(b[o+6:o+6+l-1].decode('latin1').lower())
        o+=6+l
    names=masters+[fn.lower()]
    loc=bool(struct.unpack_from('<I',b,8)[0]&0x80)
    gid=lambda i:(names[min(i>>24,len(names)-1)],i&0xFFFFFF) if i else None
    p=24+h
    while p<len(b):
        size=struct.unpack_from('<I',b,p+4)[0]; k=b[p+8:p+12]
        if k in rec:
            q=p+24
            while q<p+size:
                if b[q:q+4]==b'GRUP': q+=24; continue
                n,fl,fid=struct.unpack_from('<III',b,q+4); d=b[q+24:q+24+n]
                if fl&0x40000: d=zlib.decompress(d[4:])
                o=0; subs=[]; big=0
                while o+6<=len(d):
                    t=d[o:o+4]; l=struct.unpack_from('<H',d,o+4)[0]
                    if t==b'XXXX': big=struct.unpack_from('<I',d,o+6)[0]; o+=6+l; continue
                    if big: l,big=big,0
                    subs.append((t,d[o+6:o+6+l])); o+=6+l
                rec[k][gid(fid)]=(subs,gid,loc); q+=24+n
        p+=size
for f in order:
    if os.path.exists(os.path.join(D,f)): load(f)
g=lambda s,t:next((v for a,v in s if a==t),b'')
ed=lambda s:g(s,b'EDID')[:-1].decode('latin1')
learn=set()
for s,gid,_ in rec[b'BOOK'].values():
    d=g(s,b'DATA')
    if len(d)>=8 and d[0]&4: learn.add(gid(struct.unpack_from('<I',d,4)[0]))
T={1:'missile',2:'grenade',4:'beam',8:'flame',16:'cone',32:'barrier',64:'arrow'}
yes,no=[],collections.defaultdict(list); lost=0
for i in learn:
    if i not in rec[b'SPEL']: lost+=1; continue
    s,gid,_=rec[b'SPEL'][i]; sp=struct.unpack('<IIIfII',g(s,b'SPIT')[:24]); cast,aim=sp[4],sp[5]
    effs=[]; e=None
    for t,d in s:
        if t==b'EFID': e=gid(struct.unpack('<I',d)[0])
        if t==b'EFIT' and e in rec[b'MGEF']:
            ms,mg,_=rec[b'MGEF'][e]; dd=g(ms,b'DATA'); pr=mg(struct.unpack_from('<I',dd,0x48)[0]); ty=None; rng=0
            if pr in rec[b'PROJ']: pd=g(rec[b'PROJ'][pr][0],b'DATA'); ty=struct.unpack_from('<H',pd,2)[0]; rng=struct.unpack_from('<f',pd,12)[0]
            m,a,du=struct.unpack('<fII',d); fl=struct.unpack_from('<I',dd,0)[0]
            effs.append((bool(fl&5),struct.unpack_from('<i',dd,0x44)[0],T.get(ty,ty),m,a,du,rng,struct.unpack_from('<I',dd,0x40)[0]))
    n=f"{ed(s)}"; hurts=[x for x in effs if x[0] and x[1]==24]
    ok=aim==2 and cast in(1,2) and any(x[2] in('missile','beam') or (cast==2 and x[2]=='flame') for x in hurts)
    if ok: x=hurts[0]; yes.append(f"{n} [{'hold' if cast==2 else 'shot'} {x[2]} mag {x[3]:.0f} dur {x[5]} area {x[4]} range {x[6]:.0f} arch {x[7]} charge {sp[3]:.1f}] {i[0]}")
    else:
        why='SELF' if aim==0 else 'PLACE' if aim==4 else 'TOUCH' if aim==1 else ('HURTS but '+['self','touch','aimed','actor','place'][aim]+' '+str(hurts[0][2])) if hurts else 'NO HEALTH DAMAGE aimed at someone'
        no[why].append(n)
print(len(learn),'learnable, unresolved',lost); print('IN',len(yes)); print('\n'.join(sorted(yes)))
for k,v in no.items(): print('\nOUT',k,len(v),':',', '.join(sorted(v)))

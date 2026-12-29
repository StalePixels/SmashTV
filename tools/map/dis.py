"""Lists the code of the original, from the places in ENTRIES on, to build/map/code.lst.

`owners()` gives the bytes that are code. The listing is a part of the original: it
stays in build/.
"""
import os

import original

B = original.FIRST
mem = original.memory()
R='b c d e h l (hl) a'.split();RP=['bc','de','hl','sp'];RP2=['bc','de','hl','af'];CC='nz z nc c po pe p m'.split()
AL=['add a,','adc a,','sub ','sbc a,','and ','xor ','or ','cp '];ROT='rlc rrc rl rr sla sra sll srl'.split()
def dis(a):
    s=a;ix=None
    def n8():
        nonlocal a;v=mem[a&65535];a+=1;return v
    def n16():
        v=n8();return v|n8()<<8
    op=n8()
    while op in(0xdd,0xfd): ix='ix' if op==0xdd else 'iy';op=n8()
    disp=None
    def r(i,plain=False):
        nonlocal disp
        if ix and not plain:
            if i==6:
                if disp is None: disp=n8()
                v=disp-256 if disp>127 else disp;return f'({ix}{v:+d})'
            if i in(4,5):return ix+'hl'[i-4]
        return R[i]
    def rp(p,t=RP):return ix if ix and p==2 else t[p]
    fl=None;t=None;kind=''
    x,y,z=op>>6,op>>3&7,op&7;p,q=y>>1,y&1;H=lambda v:f'${v:04X}'
    if op==0xcb:
        if ix: disp=n8()
        o=n8();x,y,z=o>>6,o>>3&7,o&7;g=r(6) if ix else R[z];e=(','+R[z]) if ix and z!=6 and x!=1 else ''
        m=(f'{ROT[y]} {g}' if x==0 else f'{["","bit","res","set"][x]} {y},{g}')+e
    elif op==0xed:
        o=n8();x,y,z=o>>6,o>>3&7,o&7;p,q=y>>1,y&1;m=f'db $ed,${o:02x}'
        if x==1:
            if z==0:m=f'in {R[y]},(c)'
            elif z==1:m=f'out (c),{R[y] if y!=6 else 0}'
            elif z==2:m=f'{"adc" if q else "sbc"} hl,{RP[p]}'
            elif z==3:
                v=n16();m=f'ld {RP[p]},({H(v)})' if q else f'ld ({H(v)}),{RP[p]}';t=v;kind='d'
            elif z==4:m='neg'
            elif z==5:m='reti' if y==1 else 'retn';fl='ret'
            elif z==6:m=f'im {[0,0,1,2][y&3]}'
            else:m=['ld i,a','ld r,a','ld a,i','ld a,r','rrd','rld','nop','nop'][y]
        elif x==2 and z<4 and y>3:m=['ld','cp','in','ot' if y>5 else 'out'][z]+['i','d','ir','dr'][y-4]
    elif x==0:
        if z==0:
            if y==0:m='nop'
            elif y==1:m="ex af,af'"
            else:
                v=n8();t=(a+(v-256 if v>127 else v))&65535;kind='j'
                m=['djnz','jr'][y-2]+' '+H(t) if y<4 else f'jr {CC[y-4]},{H(t)}';fl='jp' if y==3 else None
        elif z==1:
            if q:m=f'add {rp(2)},{rp(p)}'
            else:v=n16();m=f'ld {rp(p)},{H(v)}';t=v;kind='i'
        elif z==2:
            if p<2:m=[f'ld ({RP[p]}),a',f'ld a,({RP[p]})'][q]
            else:
                v=n16();t=v;kind='d';g=rp(2) if p==2 else 'a';m=f'ld {g},({H(v)})' if q else f'ld ({H(v)}),{g}'
        elif z==3:m=['inc','dec'][q]+' '+rp(p)
        elif z==4:m='inc '+r(y)
        elif z==5:m='dec '+r(y)
        elif z==6:g=r(y);m=f'ld {g},${n8():02X}'
        else:m='rlca rrca rla rra daa cpl scf ccf'.split()[y]
    elif x==1:
        if op==0x76:m='halt'
        elif ix and 6 in(y,z):m=f'ld {r(y,y!=6)},{r(z,z!=6)}'
        else:m=f'ld {r(y)},{r(z)}'
    elif x==2:m=AL[y]+r(z)
    else:
        if z==0:m='ret '+CC[y]
        elif z==1:
            if q==0:m='pop '+rp(p,RP2)
            else:m=['ret','exx','jp ('+(ix or 'hl')+')','ld sp,'+(ix or 'hl')][p];fl={0:'ret',2:'ind'}.get(p)
        elif z==2:t=n16();kind='j';m=f'jp {CC[y]},{H(t)}'
        elif z==3:
            if y==0:t=n16();kind='j';m='jp '+H(t);fl='jp'
            elif y==2:m=f'out (${n8():02X}),a'
            elif y==3:m=f'in a,(${n8():02X})'
            else:m={4:f'ex (sp),{ix or "hl"}',5:'ex de,hl',6:'di',7:'ei'}[y]
        elif z==4:t=n16();kind='c';m=f'call {CC[y]},{H(t)}'
        elif z==5:
            if q==0:m='push '+rp(p,RP2)
            else:t=n16();kind='c';m='call '+H(t)
        elif z==6:m=AL[y]+f'${n8():02X}'
        else:m=f'rst ${y*8:02X}'
    return a,m,fl,t,kind
code={};own={}
def run(entries):
    st=list(entries)
    while st:
        a=st.pop()
        while B<=a<65536 and a not in code and a not in own:
            n,m,fl,t,k=dis(a);code[a]=(n,m,t,k)
            for i in range(a,n):own[i]=a
            if k in('j','c') and t>=B:st.append(t)
            if fl:break
            a=n
# the start, what the interrupts run, the commands of the tune, and code that nothing calls
ENTRIES = '''
E980 7054 70F8 7996 7B5C BBEB C76A CDDB 7692 76AD 7060 BA21 BB79 7C8D 7B52 8606 F201 F211 F290 F295 F29E F2E7 F356 F35B F360 F365 F36B F382 F633 F645 F64F F671 F681 F685 F76B F787 F7A0 F7A6 F7B5 F7BD F7F6 F7FB F8C1 F8EF B75F B774 B7A7 B7B9 B800 BA05 7C8D 7F8F F290
'''


def owners():
    run([int(v, 16) for v in ENTRIES.split()])
    return own


if __name__ == '__main__':
    owners()
    os.makedirs(os.path.join(original.TOP, 'build', 'map'), exist_ok=True)
    with open(os.path.join(original.TOP, 'build', 'map', 'code.lst'), 'w') as out:
        a = B
        while a < 65536:
            if a in code:
                n, text, _, _ = code[a]
                out.write('%04X  %s\n' % (a, text))
                a = n
            else:
                out.write('%04X  %02x\n' % (a, mem[a]))
                a += 1

# nettest.py: the game's own socket functions (decomp main/netsock.c) against a server here on this computer that sends everything back
import socket as so, threading, time
L=so.socket(); L.bind(('127.0.0.1',0)); L.listen(4); PORT=L.getsockname()[1]; got=[0]
def serve():
    while True:
        c,_=L.accept()
        def echo(c=c):
            while True:
                d=c.recv(65536)
                if not d: break
                got[0]+=len(d)
                if d==b'BYE!': break
                c.sendall(d)
            c.close()
        threading.Thread(target=echo,daemon=True).start()
threading.Thread(target=serve,daemon=True).start()
def f(n,*a): return g.call('func_00'+n,*a)[0]
S=g.scratch; A=S+0x40; BUF=g.addr('D_0029B140') if False else S+0x100      # (a little room of the test build's own)
def addr(text,port):
    b=text.encode()+b'\0'; g.w(S,'%ds'%len(b),b); a=f('1C69A0',S)&0xffffffff; p=f('1C6BC0',port)&0xffff; g.w(A,'2BHI',0,2,p,a); return a
def nettest():
    if not g.rd('D_00309030','I'): g.w(S,'6i',0,1,1,0,0,0); g.w('D_00309030','i',g.call('CreateSema',S)[0])      # (its own start isn't in C yet)
    f('1C78B0'); print('address %08x'%addr('127.0.0.1',PORT),'wrong ones',[f('1C69A0',S) for t in ('1.2.3','300000.1.1.1','a.b') if not g.w(S,'%ds'%(len(t)+1),t.encode()+b'\0')])
    addr('127.0.0.1',PORT); s=f('1C6D20',2,1); print('socket',s,'connect',f('1C6DD0',s,A))
    ok=0; t=time.time()
    for k in range(60):
        n=1+k*4; d=bytes((k*7+i*13)&0xff for i in range(n)); g.w(BUF,'%ds'%n,d); r=f('1C75C0',s,BUF,n); g.w(BUF,'%ds'%n,b'\0'*n); back=b''
        while len(back)<n:
            m=f('1C72E0',s,BUF,n-len(back))
            if m<=0: break
            back+=g.bytes(BUF,m)
        ok+=r==n and back==d
    print('messages that came back whole',ok,'of 60 in %.2f s'%(time.time()-t))
    g.w(BUF,'4s',b'BYE!'); f('1C75C0',s,BUF,4); print('after the other side has closed: recv',f('1C72E0',s,BUF,16),'close',f('1C7740',s))
    s=f('1C6D20',2,1); addr('127.0.0.1',1); print('nobody there: connect',f('1C6DD0',s,A),'error %x'%g.rd('D_0030A098','I'),'close',f('1C7740',s))
    s=f('1C6D20',2,1); addr('8.8.8.8',80); print('outside: connect',f('1C6DD0',s,A),'error %x'%g.rd('D_0030A098','I'),'close',f('1C7740',s))
    b=b'localhost\0'; g.w(S,'%ds'%len(b),b); print('localhost is %08x'%(f('1C7240',S)&0xffffffff)); b=b'example.org\0'; g.w(S,'%ds'%len(b),b); print('example.org',f('1C7240',S))
    q=[f('1C6D20',2,1) for i in range(4)]; print('sockets there are',q,[f('1C7740',x) for x in q])
nettest()

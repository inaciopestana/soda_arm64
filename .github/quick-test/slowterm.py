import sys,os,time,tty
tty.setraw(0); p=0; out=lambda s:(sys.stdout.write(s),sys.stdout.flush()); out("\x1b[2J\x1b[H\x1b[8;12H")
while True:
    b=os.read(0,16)
    if b.startswith(b"\x1b["):
        time.sleep(.03); p+=1 if b"6" in b else -1
        out("\x1b[2J\x1b[H"+"\r\n".join("page %d line %d %s"%(p,i,"x"*(abs(p)*7%40)) for i in range(26)))
    else:
        time.sleep(.04); out(b.decode())

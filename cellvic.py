import subprocess, sys, tempfile, hashlib

from pathlib import Path
gui='--gui' in sys.argv
if gui:
    sys.argv.remove('--gui')
if len(sys.argv) not in (2,3):
    sys.exit("python3 cellvic.py [--gui] ROM.bin [app.cvx]")
rom=Path(sys.argv[1])
if hashlib.sha256(rom.read_bytes()).hexdigest()!='0a4ea8da05728e9b31bdb6c250344349d4591981876da2169fa4e1455e9a1913':
    sys.exit('Expected the unpacked PDXK 1.5I ROM')
args=[str(Path(f).resolve()) for f in sys.argv[1:]]
tmp=tempfile.TemporaryDirectory()
out=Path(tempfile.mkdtemp(prefix="cellvic-",dir="."))
print("Screenshots",out)
p=subprocess.Popen([Path(__file__).resolve().parent/'src/cloudpilot/cellvic',*args],cwd=tmp.name,stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
def frame(cmd,name):
    if cmd:
        print(cmd,file=p.stdin,flush=True)
    if p.stdout.readline().strip()!='ready':
        sys.exit('Emulation failed')
    b=(Path(tmp.name)/'lcd.pgm').read_bytes()
    assert b.startswith(b'P5\n160 160\n255\n') and len(b)==25615
    (out/(name+'.pgm')).write_bytes(b)
    print(name,len(set(b[15:])),flush=True)
frame(None,'after-calibration')
frame('-1 900','setup')
frame('46 146','transition')
frame('-1 500','launcher')
if len(sys.argv)==3: frame('-3 1','app')
if gui:
    import tkinter as tk
    root=tk.Tk()
    root.title('CellVic 1.5I')
    lcd=tk.Label(root,bd=0,highlightthickness=0)
    lcd.pack()
    def display(cmd=None):
        if cmd:
            frame(cmd,'latest')
        lcd.photo=tk.PhotoImage(file=str(Path(tmp.name)/'lcd.pgm')).zoom(3)
        lcd.configure(image=lcd.photo)
    display()
    lcd.bind('<Button-1>',lambda e:display(f'{e.x//3} {e.y//3}'))
    tk.Button(root,text="Advance 300 steps",command=lambda:display("-1 300")).pack(fill='x')
    root.mainloop()
else:
    for i,line in enumerate(sys.stdin):
        x,y=map(int,line.split())
        if not ((0<=x<160 and 0<=y<160) or (x==-1 and 0<=y<=10000)):
            sys.exit('Invalid x y or -1 steps')
        frame(f'{x} {y}','touch'+str(i))
p.stdin.close()
sys.exit(p.wait())

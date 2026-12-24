"""Eight distinct proposed complete snapshots race for the same immutable receipt."""
import subprocess, sys, tempfile
exe=sys.argv[1]
with tempfile.TemporaryDirectory() as root:
    subprocess.run([exe,root,'0'],check=True)
    ps=[subprocess.Popen([exe,root,str(n)],text=True,stdin=subprocess.PIPE,stdout=subprocess.PIPE) for n in range(1,9)]
    try:
        for p in ps: assert p.stdout.readline().strip()=='ready'
        for p in ps: p.stdin.write('start\n');p.stdin.flush()
        results=[(i,p.communicate(timeout=10)[0].strip(),p.returncode) for i,p in enumerate(ps,1)]
        winners=[i for i,result,code in results if result=='created' and code==0]
        assert len(winners)==1 and sum(result=='conflict' and code==0 for _,result,code in results)==7,results
        restored=int(subprocess.check_output([exe,root,'9'],text=True))
        assert restored==winners[0],(winners,restored)
    finally:
        for p in ps:
            if p.poll() is None:p.kill();p.wait()
print('PERSONAL_CHECKPOINT_EIGHT_PROCESS_ONE_PUBLISHER_OK')

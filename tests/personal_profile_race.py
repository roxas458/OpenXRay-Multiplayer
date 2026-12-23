"""Simultaneous writers from separate endpoint processes must not both commit."""
import subprocess
import sys
import tempfile

exe = sys.argv[1]
with tempfile.TemporaryDirectory(prefix="oxrmp_player_race_") as folder:
    subprocess.run([exe, folder, "0"], check=True, timeout=5)
    jobs = []
    try:
        for i in range(1, 9):
            job = subprocess.Popen([exe, folder, str(i)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
            jobs.append(job)
        assert all(job.stdout.readline().strip() == "ready" for job in jobs)
        for job in jobs:
            job.stdin.write("go\n")
            job.stdin.flush()
        replies = [job.communicate(timeout=5)[0].strip() for job in jobs]
        assert all(job.returncode == 0 for job in jobs), replies
        assert replies.count("updated") == 1 and replies.count("conflict") == 7, replies
        restored = subprocess.check_output([exe, folder, "9"], timeout=5, text=True).strip()
        assert int(restored) == replies.index("updated") + 1
        print("8 concurrent writers, one CAS winner; ninth process restored the winner's exact state")
    finally:
        for job in jobs:
            if job.poll() is None:
                job.kill()
            job.wait()

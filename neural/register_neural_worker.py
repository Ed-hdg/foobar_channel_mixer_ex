from pathlib import Path
import os, struct, sys
root=Path(sys.argv[1]).resolve()
if struct.calcsize('P') != 8 or not (root/'bridge_worker.py').is_file() or not (root/'.venv'/'Scripts'/'python.exe').is_file():
    raise SystemExit('Expected an installed x64 Worker v0.5.1 or later')
config=Path(os.environ['LOCALAPPDATA'])/'CMXNeural'
config.mkdir(exist_ok=True)
tmp=config/'worker_path.tmp'
tmp.write_text(str(root)+'\n',encoding='utf-8')
os.replace(tmp,config/'worker_path.txt')
print('Registered:',root)

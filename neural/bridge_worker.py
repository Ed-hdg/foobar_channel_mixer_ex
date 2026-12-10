"""CMX bridge v1: one in-flight request, mapped float32 PCM, atomic control files."""
import argparse, json, mmap, os, time, traceback
from pathlib import Path
import numpy as np
MAX_FRAMES=6*192000
INPUT_BYTES=MAX_FRAMES*2*4
OUTPUT_BYTES=MAX_FRAMES*7*2*4
SIZE=INPUT_BYTES+OUTPUT_BYTES
SOURCES=['drums','bass','other','vocals','guitar','piano']

def publish(path,obj):
    tmp=path.with_suffix('.tmp'); tmp.write_text(json.dumps(obj),encoding='ascii'); os.replace(tmp,path)

class Separator:
    def __init__(self,model,device,mock):
        self.mock=mock; self.device=device; self.names=SOURCES[:6 if model.endswith('6s') else 4]
        if not mock:
            import torch, torchaudio
            from demucs.pretrained import get_model
            from demucs.apply import apply_model
            self.torch=torch; self.ta=torchaudio; self.apply=apply_model
            if device=='cuda' and not torch.cuda.is_available(): raise RuntimeError('CUDA unavailable')
            self.model=get_model(model).eval().to(device)
            if set(self.model.sources)!=set(self.names): raise RuntimeError('Unexpected model sources')
            self.run(np.zeros((2,44100),np.float32),44100)
    def run(self,x,rate):
        if self.mock:
            y=np.zeros((len(self.names),2,x.shape[1]),np.float32); y[0]=x*.25; y[1]=x*.5
        else:
            t=self.torch; z=t.from_numpy(x.copy()); original=z.shape[-1]; sr=self.model.samplerate
            if rate!=sr: z=self.ta.functional.resample(z,rate,sr)
            ref=z.mean(0); mean=ref.mean(); std=ref.std(unbiased=False).clamp_min(1e-8)
            with t.inference_mode():
                y=self.apply(self.model,((z-mean)/std)[None],device=self.device,shifts=0,split=True,overlap=.25,segment=6,progress=False)[0].cpu()*std+mean/len(self.names)
            if rate!=sr: y=self.ta.functional.resample(y,sr,rate)
            y=y[..., :original]; y=t.nn.functional.pad(y,(0,original-y.shape[-1]))
            y=y[[self.model.sources.index(n) for n in self.names]].numpy()
        residual=x-y.sum(axis=0,dtype=np.float32)
        out=np.concatenate((y,residual[None]),axis=0)
        if not np.isfinite(out).all(): raise ValueError('Non-finite output')
        return out

def main():
    p=argparse.ArgumentParser(); p.add_argument('session',type=Path); p.add_argument('--model',choices=['htdemucs','htdemucs_6s'],default='htdemucs_6s'); p.add_argument('--device',choices=['cuda','cpu'],default='cuda'); p.add_argument('--mock',action='store_true'); a=p.parse_args(); d=a.session
    try:
        with open(d/'pcm.bin','r+b') as f, mmap.mmap(f.fileno(),SIZE,access=mmap.ACCESS_WRITE) as mm:
            sep=Separator(a.model,a.device,a.mock); publish(d/'ready.json',{'protocol':1,'sources':sep.names+['residual'],'mock':a.mock})
            while not (d/'stop').exists():
                req=d/'request.txt'
                if not req.exists(): time.sleep(.002); continue
                seq=0
                try:
                    seq,frames,rate=map(int,req.read_text().split()); req.unlink()
                    if not 0<frames<=MAX_FRAMES or not 8000<=rate<=192000 or frames>6*rate: raise ValueError('Invalid request dimensions')
                    x=np.frombuffer(mm,dtype='<f4',count=frames*2).reshape(frames,2).T.copy()
                    if not np.isfinite(x).all(): raise ValueError('Non-finite input')
                    start=time.perf_counter(); out=sep.run(x,rate); elapsed=time.perf_counter()-start
                    raw=out.transpose(0,2,1).astype('<f4',copy=False).tobytes(); mm[INPUT_BYTES:INPUT_BYTES+len(raw)]=raw
                    # Atomic publication is the ownership handoff, after mapped writes.
                    tmp=d/'response.tmp'; tmp.write_text(f'{seq} 0 {len(out)} {elapsed:.9f}\n'); os.replace(tmp,d/'response.txt')
                except Exception:
                    traceback.print_exc(); req.unlink(missing_ok=True); tmp=d/'response.tmp'; tmp.write_text(f'{seq} 1 0 0\n'); os.replace(tmp,d/'response.txt')
    except Exception as e:
        publish(d/'error.json',{'error':str(e)}); raise
if __name__=='__main__': main()

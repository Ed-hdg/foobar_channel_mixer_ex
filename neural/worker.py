import argparse, json, time, sys, struct, platform
from pathlib import Path

def metrics(seconds, elapsed):
    return {'audio_seconds': seconds, 'inference_seconds': elapsed, 'speed_x': seconds/max(elapsed,1e-9), 'real_time_factor': elapsed/max(seconds,1e-9)}

def main():
    p=argparse.ArgumentParser(description='CMX Neural Worker prototype: offline separation and benchmark')
    p.add_argument('audio', nargs='?', type=Path)
    p.add_argument('--model', choices=['htdemucs','htdemucs_6s'], default='htdemucs')
    p.add_argument('--segment', type=int, choices=range(2,8), default=6)
    p.add_argument('--seconds', type=float, default=30, help='0 = entire file')
    p.add_argument('--device', choices=['cuda','cpu'], default='cuda')
    p.add_argument('--output',type=Path,default=Path('results'))
    p.add_argument('--check',action='store_true')
    a=p.parse_args()
    if not a.check and (not a.audio or not a.audio.is_file()): p.error('Provide an existing stereo WAV or FLAC file.')
    if a.seconds<0: p.error('--seconds must be nonnegative')
    import torch, torchaudio, soundfile as sf
    from demucs.pretrained import get_model
    from demucs.apply import apply_model
    info={'python':platform.python_version(),'bits':struct.calcsize('P')*8,'torch':torch.__version__,'cuda_runtime':torch.version.cuda,'cuda_available':torch.cuda.is_available()}
    if torch.cuda.is_available():
        info.update(gpu=torch.cuda.get_device_name(0),vram_gib=torch.cuda.get_device_properties(0).total_memory/2**30)
    print(json.dumps(info,indent=2),flush=True)
    if a.device=='cuda' and not torch.cuda.is_available(): raise RuntimeError('CUDA unavailable. Check NVIDIA driver and installed torch wheel.')
    if a.check:
        if a.device=='cuda': print('CUDA test:',(torch.ones(4,device='cuda')*2).cpu().tolist())
        return
    with sf.SoundFile(a.audio) as f:
        if f.channels!=2: raise ValueError('Use stereo input, not multichannel.')
        rate=f.samplerate
        data=f.read(frames=min(len(f),int(a.seconds*rate)) if a.seconds else -1,dtype='float32',always_2d=True)
    if len(data)==0: raise ValueError('Empty input')
    x=torch.from_numpy(data.T.copy())
    print('Loading model (first run downloads weights)...',flush=True)
    t=time.perf_counter(); model=get_model(a.model).eval().to(a.device); load_time=time.perf_counter()-t
    if rate!=model.samplerate: x=torchaudio.functional.resample(x,rate,model.samplerate)
    ref=x.mean(0); mean=ref.mean(); std=ref.std().clamp_min(1e-8); mix=(x-mean)/std
    def sync():
        if a.device=='cuda': torch.cuda.synchronize()
    def infer(z):
        with torch.inference_mode(): return apply_model(model,z[None],device=a.device,shifts=0,split=True,overlap=.25,segment=a.segment,progress=False)[0].cpu()
    print('Warm-up...',flush=True); infer(mix[:,:min(mix.shape[-1],model.samplerate*a.segment)]); sync()
    if a.device=='cuda': torch.cuda.reset_peak_memory_stats()
    print('Benchmarking...',flush=True); sync(); t=time.perf_counter(); y=infer(mix); sync(); elapsed=time.perf_counter()-t
    y=y*std+mean/len(model.sources)
    report={**info,**metrics(x.shape[-1]/model.samplerate,elapsed),'model':a.model,'sources':list(model.sources),'segment_seconds':a.segment,'sample_rate':model.samplerate,'overlap':.25,'shifts':0,'model_load_seconds':load_time,'peak_allocated_vram_gib':torch.cuda.max_memory_allocated()/2**30 if a.device=='cuda' else None,'peak_reserved_vram_gib':torch.cuda.max_memory_reserved()/2**30 if a.device=='cuda' else None,'reconstruction_rms':float((x-y.sum(0)).square().mean().sqrt())}
    dest=a.output/(a.audio.stem+'_'+a.model+'_seg'+str(a.segment)); dest.mkdir(parents=True,exist_ok=True)
    for name,stem in zip(model.sources,y): sf.write(dest/(name+'.wav'),stem.numpy().T,model.samplerate,subtype='FLOAT')
    sf.write(dest/'mixture.wav',x.numpy().T,model.samplerate,subtype='FLOAT')
    (dest/'benchmark.json').write_text(json.dumps(report,indent=2),encoding='utf-8'); print(json.dumps(report,indent=2)); print('Results:',dest.resolve())

if __name__=='__main__':
    try: main()
    except Exception as e:
        print(f'ERROR: {e}',file=sys.stderr); raise

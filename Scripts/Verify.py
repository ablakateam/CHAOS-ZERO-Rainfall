"""Run a packaged game with per-run evidence and sample the whole GPU externally."""
from pathlib import Path
import argparse,sys,time,subprocess,csv,json,statistics,math,re,os
from TestProcesses import run_test
import DiskBudget as disk
root=Path(__file__).resolve().parents[1]
# Unreal moves the mouse by nothing every 50 s to keep the screen awake. Sleeping displays then wake up,
# and a frame of half a second lands in the measurement. Offscreen runs never need the screen.
os.environ.setdefault('UE-DisallowScreenSaverInhibitor','1')
R5_PLUS=('R5','R6','R7','R8','R9','R10','R11','R12','R13')
R4_PLUS=('R4',*R5_PLUS)
R3_PLUS=('R3',*R4_PLUS)
R2_PLUS=('R2',*R3_PLUS)
V40_PLUS=('40','41',*R2_PLUS)
parser=argparse.ArgumentParser(allow_abbrev=False)
parser.add_argument('config',choices=('Shipping','Development'))
parser.add_argument('mode')
parser.add_argument('tag')
parser.add_argument('--scratch-frames',action='store_true',
                    help='For Scratch_ movie diagnostics only. Session40 discards frames after clean validation.')
parser.add_argument('--revision','-Revision',choices=('3','31','32','33','34','35','36','37','38','39',*V40_PLUS),default='3')
parser.add_argument('--candidate')
parser.add_argument('--peak-working-set',action='store_true',
                    help='Read the Shipping child PeakWorkingSetSize on each existing GPU sample')
parser.add_argument('--vram7', action='store_true', help='Sample the adapter and Shipping child before and during an R6 to R13 run')
parser.add_argument('--size',choices=('640x360','1600x900','1920x1080','2560x1440','3840x2160','5120x1440'))
args,flags=parser.parse_known_args()
if args.size:
 if args.revision not in R3_PLUS or any(x.lower().startswith(('-resx=', '-resy=', '-zerouhd')) for x in flags):parser.error('Use --size only with R3 to R13, without extra size flags')
 width,height=map(int,args.size.split('x'))
else:width,height=(3840,2160) if '-ZeroUHD' in flags else (1920,1080)
look6=any(x.lower().partition('=')[0]=='-zerolookmovie6' for x in flags)
if look6:
 required={'-ZeroWO2=Look5','-ZeroLookMovie6','-ZeroNova6','-ZeroLive5','-ZeroVoice5'}
 if (args.revision not in ('R6','R7','R8','R9','R10','R11','R12','R13') or args.mode!='Movie' or args.config!='Development'
     or (width,height)!=(1920,1080) or not required<=set(flags)
     or sum(x.lower().startswith('-zerowo2=') for x in flags)!=1
     or any(x.lower().partition('=')[0] in ('-zerohudproof','-zeronolut5','-zeropreviousscene5',
         '-zeropreviousrig5','-resx','-resy') for x in flags)):
  parser.error('Full Look5 requires R6 Development Movie 1920x1080 with '+ ' '.join(sorted(required)))
if any(x.lower().startswith('-zerowo2=') for x in flags):
 if args.mode!='Movie' or args.revision not in R3_PLUS or args.config!='Development':parser.error('WO2 film needs R3 to R13 Development Movie')
 for flag in ('-UseFixedTimeStep','-FPS=30','-DeterministicAudio','-ZeroJpeg39'):
  if flag not in flags:flags.append(flag)
config,mode,tag=args.config,args.mode,args.tag
if any(f.lower().partition('=')[0] in ('-zeroscaleprobe7','-zeromemoryprobe7','-zeronative7','-zerowindow7') for f in flags):
 parser.error('Select ScaleProbe7 as a mode. Interactive flags are never accepted.')
sets7=[f for f in flags if f.lower().partition('=')[0]=='-zeroscaleset7']
if sets7 and (mode!='ScaleProbe7' or sets7 not in (['-ZeroScaleSet7=Base'],['-ZeroScaleSet7=Full'],['-ZeroScaleSet7=Owner'])):
 parser.error('Use -ZeroScaleSet7=Base, -ZeroScaleSet7=Full or -ZeroScaleSet7=Owner only in ScaleProbe7')
if mode.lower().partition('=')[0]=='memoryprobe7':
 if (mode!='MemoryProbe7' or args.revision not in ('R7','R8','R9','R10','R11','R12','R13') or config!='Development' or
     args.size!='3840x2160' or flags not in ([],['-d3d11'])):
  parser.error('MemoryProbe7 is a separate fixed R7 to R13 Development allocation diagnostic')
 flags=['-d3d11','-ZeroQuality=2','-ZeroSeed=2099','-ZeroScaleSet7=Owner']
if mode.lower().partition('=')[0]=='scaleprobe7':
 if mode!='ScaleProbe7' or args.revision not in ('R7','R8','R9','R10','R11','R12','R13') or config!='Shipping' or args.size not in ('3840x2160','1600x900'):
  parser.error('ScaleProbe7 requires Shipping R7 to R13 and a fixed 3840x2160 or 1600x900 output')
 if [f for f in flags if f not in sets7] not in ([],['-d3d11']):parser.error('ScaleProbe7 uses its own fixed profile')
 flags=['-d3d11','-ZeroQuality=2','-ZeroSeed=2099',*sets7]
 args.vram7=True
 # Link Owner/Full/Base to the same Shipping payload before starting timers.
 args.peak_working_set=True
if args.vram7 and (args.revision not in ('R6','R7','R8','R9','R10','R11','R12','R13') or config!='Shipping' or mode not in ('ScaleProbe7','TitlePerf','GamePerf','StressPerf','DuelPerf')):
 parser.error('VRAM sampling needs a Shipping display or performance run')
if args.peak_working_set:
 if config!='Shipping' or mode not in ('TitlePerf','GamePerf','StressPerf','ScaleProbe7','DuelPerf') or args.revision not in R3_PLUS:
  parser.error('--peak-working-set needs a Shipping performance run or R7 to R13 ScaleProbe7')
 import MemoryPerf5
 memory5={'source':'Shipping child OS PeakWorkingSetSize through last successful GPU poll','samples':0}
if args.revision in R5_PLUS and not tag.startswith(args.revision+'_'):parser.error(f'Use an {args.revision}_ capture tag for {args.revision}')
if args.revision in R4_PLUS:
 try:os.environ['CHAOS_ZERO_RESERVE_GIB']=str(max(100,disk.reserve_bytes()//disk.GIB))
 except ValueError as error:parser.error(str(error))
if any(flag.lower().partition('=')[0]=='-zerostressperf' for flag in flags):
 parser.error('Use StressPerf as the mode, without an extra switch')
if any(flag.lower().partition('=')[0]=='-zerogameperf' for flag in flags):
 parser.error('Use GamePerf as the mode, without an extra switch')
if mode.lower().partition('=')[0]=='gameperf':
 if mode!='GamePerf' or config!='Shipping' or args.revision not in R4_PLUS or (width,height)!=(2560,1440):
  parser.error('GamePerf requires R4 to R13 Shipping --size 2560x1440')
 preset=['-d3d11','-ZeroQuality=2','-ZeroSeed=2099']
 if any(s not in preset for s in flags):parser.error('GamePerf uses High / seed 2099 with no capture or FPS limit')
 flags=preset
if any(flag.lower().partition('=')[0]=='-zeroduelperf' for flag in flags):
 parser.error('Use DuelPerf as the mode, without an extra switch')
if mode.lower().partition('=')[0]=='duelperf':
 if mode!='DuelPerf' or config!='Shipping' or args.revision not in ('R8','R9','R10','R11','R12','R13') or ((width,height)!=(2560,1440) and not ((width,height)==(3840,2160) and '-ZeroPerfEcho11' in flags)):
  parser.error('DuelPerf requires R8 to R13 Shipping --size 2560x1440, or 3840x2160 with -ZeroPerfEcho11')
 # A live match against AXIOM. The only choice is how long to watch it.
 span=[s for s in flags if re.fullmatch(r'-ZeroDuelSeconds=[1-9][0-9]{1,2}',s)]
 # R11 and later have a second duel with its own rules and shadows. It is measured apart, never in place of the plain one.
 echo=[s for s in flags if s=='-ZeroPerfEcho11']
 if echo and (args.revision not in ('R11','R12','R13') or len(echo)>1 or 'Echo' not in args.tag):parser.error('-ZeroPerfEcho11 requires R11 to R13, once, and Echo in the tag')
 preset=['-d3d11','-ZeroQuality=2','-ZeroSeed=2099']
 if len(span)>1 or any(s not in preset+span+echo for s in flags):parser.error('DuelPerf uses High with no capture or FPS limit. Optional: -ZeroDuelSeconds=30..900 -ZeroPerfEcho11')
 flags=preset+span+echo
if mode.lower().partition('=')[0]=='stressperf':
 if mode!='StressPerf' or config!='Shipping' or args.revision not in R4_PLUS or (width,height)!=(1920,1080):
  parser.error('StressPerf requires R4 to R13 Shipping at 1920x1080')
 # Match Q41StressQ. Never run this workload with a capture or a fixed timestep.
 preset=['-d3d11','-ZeroQuality=2','-ZeroSeed=2099']
 if any(s not in preset for s in flags):parser.error('StressPerf uses the fixed High / seed 2099 preset')
 flags=preset
# InputProof schedules charge/jump assertions in ticks at 30 Hz. An
# explicit cadence or -ZeroVariableKeys40 still allows diagnostic runs.
if args.revision in V40_PLUS and mode=='Keys' and '-ZeroVariableKeys40' not in flags:
 if not any(x.lower().startswith('-fps=') for x in flags):flags.append('-FPS=30')
 if '-UseFixedTimeStep' not in flags:flags.append('-UseFixedTimeStep')
if not re.fullmatch(r'[A-Za-z0-9_-]+',tag):parser.error('Invalid test tag')
if any(flag.lower().startswith(('-zerodir=', '-userdir=', '-abslog=')) for flag in flags):
 parser.error('Verify manages capture, profile and log locations under the new test tag')
if args.revision in R3_PLUS and (args.scratch_frames or any(t.lower().partition('=')[0] in ('-fullscreen','-d3d12','-dx12','-vulkan') for t in flags)):parser.error('R3 to R13 use retained D3D11 evidence')
if args.scratch_frames and (not tag.startswith('Scratch_') or mode!='Movie' or args.revision not in ('40','41')
                            or config!='Shipping' or '-d3d11' not in flags):
 parser.error('--scratch-frames requires a Shipping Scratch_ movie on 40 or 41 with -d3d11')
release='Rainfall' if args.revision=='3' else f'Rainfall{args.revision}'
exe=root/'Builds'/release/config/'Windows/CHAOS_ZERO.exe'
if args.candidate is not None:
 if args.revision not in R4_PLUS or not re.fullmatch(r'[a-zA-Z0-9_-]+',args.candidate):parser.error('Invalid R4 to R13 candidate')
 exe=root/'Builds'/release/'Candidates'/args.candidate/config/'Windows/CHAOS_ZERO.exe'
if not exe.is_file():parser.error(f'Missing executable: {exe}')
if args.revision in R5_PLUS:
 label=exe.with_name('RainfallVersion.txt')
 if not label.is_file() or label.read_text(encoding='utf-8-sig').strip()!=args.revision:parser.error('Unexpected packaged version')
out=root/'Tests'/tag
try:
 disk.preflight(out,disk.estimate(['-Zero'+mode,f'-ResX={width}',f'-ResY={height}',*flags]))
except (ValueError,disk.LowSpace) as error:
 parser.error(str(error))
out.mkdir(exist_ok=False,parents=True)
if args.peak_working_set:
 # Identify the exact program, content and cutaway files before the timed launch.
 # Hashing stops before the GPU sampler or timers are started.
 memory5['payload']=MemoryPerf5.payload(exe.parent)
if '-ZeroIsolate39' in flags:
 if args.revision not in ('39',*V40_PLUS) or mode!='Movie' or not {'-ZeroFx38','-ZeroStem39'}<=set(flags):
  parser.error('Isolated markers require the 3.9 audio bench')
 # This is the test's private profile, created after the new-directory guard.
 ini=out/'Profile/Saved/Config/Windows/GameUserSettings.ini'
 ini.parent.mkdir(parents=True,exist_ok=False)
 ini.write_text('[/Script/CHAOS_ZERO.ZeroRainSettings]\nVersion=5\n\n[Zero]\nVolume1=0\nVolume3=0\n',encoding='utf8')
 (out/'audio39.json').write_text(json.dumps(dict(Volume1=0,Volume3=0,profile='private'),indent=2))
if '-d3d11' not in flags: flags.append('-d3d11')
cmd=[str(exe),'-windowed',f'-ResX={width}',f'-ResY={height}','-ForceRes','-unattended','-nosplash','-RenderOffscreen','-UserDir='+str(out/'Profile'),'-Zero'+mode,'-ZeroDir='+str(out),'-abslog='+str(out/'session.log'),*flags]
if '-ZeroLab' in flags:
 if args.revision not in R2_PLUS or config!='Development':parser.error('MotionLab requires R2 to R13 Development')
 cmd.insert(1,'/Game/Zero/Motion/MotionLab')
(out/'command.json').write_text(json.dumps(cmd,indent=2))
# Aggregate load on all logical CPUs, sampled alongside the entire GPU.
import ctypes
def system_counters():
 counters=[ctypes.c_ulonglong() for i in range(3)]
 if not ctypes.windll.kernel32.GetSystemTimes(*map(ctypes.byref,counters)):raise OSError("GetSystemTimes failed")
 return [x.value for x in counters]
cpu=system_counters()
start=time.monotonic()
with open(out/'gpu.csv','w') as f:
 f.write('elapsed_s,util_percent,device_vram_MiB,watts,cpu_percent\n')
 def sample_gpu():
  v=subprocess.check_output(['nvidia-smi','--query-gpu=utilization.gpu,memory.used,power.draw','--format=csv,noheader,nounits'],text=True,timeout=5,creationflags=subprocess.CREATE_NO_WINDOW)
  now=system_counters()
  idle,kernel,user=[a-b for a,b in zip(now,cpu)]
  cpu[:]=now
  pct=100*(1-idle/max(1,kernel+user))
  f.write('%.3f,%s,%.2f\n'%(time.monotonic()-start,v.strip(),pct));f.flush()
  if args.peak_working_set:MemoryPerf5.poll(exe,memory5,time.monotonic()-start)
 # Keep GPU sampling inside the packaged-test guard.
 code=run_test(cmd,out,timeout=900 if mode=='Movie' else 1200 if mode=='DuelPerf' else 440,sample=sample_gpu,**({'telemetry7':True} if args.vram7 else {}))
if args.peak_working_set:
 (out/'memory5.json').write_text(json.dumps(memory5,indent=2),encoding='utf8')
(out/'exit.txt').write_text(str(code))
print('Exit',code)
if code:sys.exit(code)
if not (out/'checks.txt').is_file():
 # Early RequestExit on a rig or asset failure can still return exit code 0.
 # Preserve the engine log and give the caller a failing verdict, never a
 # guessed successful capture or a Python traceback.
 sys.exit(f'No in-game verdict for {tag}. Check {out/"session.log"} and {out/"processes.json"}.')
raw=(out/'checks.txt').read_bytes()
if not raw.strip():sys.exit(f'Empty in-game verdict for {tag}')
verdict=raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
print(verdict)
# A successful process exit alone did not catch a failed capture write.
if args.revision in V40_PLUS and re.search(r'(?m)^FAIL\b',verdict):sys.exit(1)
if look6 and ('PASS Look5 / 800 captured' not in verdict or not (out/'SFX.wav').is_file()
             or not (out/'lens38.csv').is_file() or len(list(out.glob('frame_*.jpg')))!=800):
 sys.exit('Incomplete continuous Look5 capture. Check the candidate and its evidence.')
if args.vram7 and not all((out/f).is_file() for f in ('vram7.csv','vram7.json')):
 sys.exit('Missing high frequency VRAM records')
if mode=='MemoryProbe7':
 reports=list((out/'Profile').rglob('*.memreport'))
 if len(reports)<2 or not all(p.stat().st_size for p in reports):
  sys.exit('Missing menu or game memreport -full from the Development allocation diagnostic')
 print('Private local reports',[(f.name,f.stat().st_size) for f in reports])
if mode in ('ScaleProbe7','MemoryProbe7'):
 if not all((out/f).is_file() and (out/f).stat().st_size>0 for f in ('display7.csv','frames.csv')):
  sys.exit('Missing scale probe evidence')
 sys.exit(code)
if mode=='Keys':sys.exit(code)
rows=list(csv.DictReader(open(out/'frames.csv')))
gpu=list(csv.DictReader(open(out/'gpu.csv')))
stats={}
if args.peak_working_set:stats['shipping_memory5']=memory5
for i,key in enumerate(['idle','traversal','reaction','other','stress']):
 s=[r for r in rows if int(r['stage'])==i and float(r['frame_ms'])>0]
 if not s:continue
 avg=lambda k:round(statistics.mean(float(r[k]) for r in s),3)
 vals=sorted(float(r['frame_ms']) for r in s)
 stats[key]=dict(n=len(s),fps=round(1000/avg('frame_ms'),2),median_ms=statistics.median(vals),p99_ms=vals[math.ceil(.99*len(s))-1],p95_ms=vals[math.ceil(.95*len(s))-1],peak_bits=max(int(r['fragments']) for r in s),**{k:avg(k) for k in ['frame_ms','game_ms','render_ms','gpu_ms','draws','step_ms','voices','particles']})
if mode=='GamePerf':
 if not verdict.startswith('PASS Shipping gameplay 2560x1440 ') or not rows:sys.exit('Missing gameplay verdict')
 last=0.
 for row in rows:
  dt=float(row['frame_ms'])
  t=float(row['time'])
  if row['stage']!='1' or row['run']!='1' or not (math.isfinite(dt) and dt>0 and math.isfinite(t) and t>last and abs((t-last)*1000-dt)<.002):
   sys.exit('Incomplete GamePerf wall-clock coverage')
  last=t
 if last<20 or f", {len(rows)} frames, cap 0.00, vsync 0" not in verdict:sys.exit('Short GamePerf measurement')
 route=stats['traversal']
 route.update(elapsed_s=last,budget_ms=16.7,within_budget=route['p95_ms']<=16.7,
              airborne_frames=sum(int(r['air']) for r in rows),launches=int(rows[-1]['launches']))
if mode=='DuelPerf':
 if not verdict.startswith(f'PASS Shipping duel {width}x{height}, ') or not rows:sys.exit('Missing duel verdict')
 def spread(part):
  if not part:return None
  one=lambda k,q:round(sorted(float(r[k]) for r in part)[math.ceil(q*len(part))-1],3)
  return dict(n=len(part),frame_p50=one('frame_ms',.5),frame_p95=one('frame_ms',.95),frame_p99=one('frame_ms',.99),frame_max=one('frame_ms',1.),
              game_mean=round(statistics.mean(float(r['game_ms']) for r in part),3),game_p95=one('game_ms',.95),gpu_p95=one('gpu_ms',.95),
              over_33ms=sum(float(r['frame_ms'])>33.4 for r in part))
 run=[r for r in rows if r['screen']==rows[0]['screen']]
 duel={name:spread([r for r in run if r['duel']==str(i) and r['crushed']=='0']) for i,name in enumerate(('count','fight','burial','closed'),1)}
 duel.update(all=spread(rows),down=spread([r for r in rows if r['crushed']=='1']),results=spread([r for r in rows if r['screen']!=rows[0]['screen']]),budget_ms=16.7)
 # One line per match second is enough to see whether rounds leave anything behind.
 opened=[r for a,r in zip([None]+rows,rows) if r['duel']=='1' and (a is None or a['duel']!='1')]
 duel['round_starts']=[dict(t=round(float(r['time']),1),objects=int(r['objects']),process_mib=int(r['process_mib']),ruins=int(r['ruins'])) for r in opened]
 duel['peak']={k:max(int(r[k]) for r in rows) for k in ('masonry','runout','ruins','bits','fires','objects','process_mib','voices')}
 if echo:duel.update(mode='ECHO',**{name:spread([r for r in rows if r['duel']==str(i)]) for i,name in ((5,'vision'),(6,'rewind'))})
 stats['duel']=duel
if mode=='StressPerf':
 samples=[r for r in rows if int(r['stage'])==4 and float(r['frame_ms'])>0]
 if {int(r['phase']) for r in samples}!={16,19}:sys.exit('Missing stress phase')
 times=sorted(float(r['game_ms']) for r in samples)
 # The historical target is the frame-weighted game-thread mean across
 # both phases. Keep a missed budget visible without discarding the data.
 stress=stats['stress']
 stress.update(game_p95_ms=times[math.ceil(.95*len(times))-1],game_budget_ms=3.5,
               within_budget=statistics.mean(times)<=3.5)
 for phase,key in ((16,'impact'),(19,'district')):
  values=[float(r['game_ms']) for r in samples if int(r['phase'])==phase]
  stress[key]=dict(n=len(values),game_ms=round(statistics.mean(values),3))
for k in ('cpu_percent','util_percent','device_vram_MiB'):
 stats['whole_device_mean_'+k]=round(statistics.mean(float(r[k]) for r in gpu),2)
stats['whole_device_peak_mib']=max(int(r['device_vram_MiB']) for r in gpu)
stats['whole_device_peak_util']=max(int(r['util_percent']) for r in gpu)
(out/'summary.json').write_text(json.dumps(stats,indent=2))
if args.scratch_frames:
 # Written only on success, in the fresh directory created by this invocation.
 from Session40 import scratch_manifest
 with (out/'scratch-frames.json').open('x',encoding='utf8') as marker:
  json.dump(scratch_manifest(out,args.revision),marker)
print(stats)
sys.exit(code)


from pathlib import Path
import sys, csv, json
sys.path.insert(0,str(Path(__file__).resolve().parent))
import verify_model as V
import numpy as np
base=V.BASE
price,ad,invest=np.meshgrid(np.arange(32,36.001,.5),np.arange(.3,.5001,.025),np.arange(0,.2001,.025),indexing='ij')
r,_=V.run({'Price':price.ravel(),'AdShare':ad.ravel(),'InvestmentShare':invest.ravel()})
keys=list(r)
with (base/'refined_sweep.csv').open('w',newline='',encoding='utf-8-sig') as f:
 w=csv.writer(f);w.writerow(keys)
 for j in range(price.size):w.writerow([float(r[k][j]) for k in keys])
feasible=(r['Operating']>.5)&(r['EquilibriumPassed']>.5)&(r['NetResult']>=0)&(r['Profit']>0)
i=int(np.argmax(np.where(feasible,r['Profit'],-np.inf)))
best={k:float(r[k][i]) for k in ['Price','AdShare','InvestmentShare']}
report={'grid':{'runs':int(price.size),'feasible':int(np.sum(feasible))},'best_grid_parameters':best}
for dt in [.01,.001]:
 result,_=V.run(best,dt=dt,keep_trace=dt==.001);report['winner_dt_'+str(dt)]=V.scalars(result);assert result['EquilibriumPassed'][0]>.5
r,_=V.run(best,months=960);report['long_horizon']=V.scalars(r);assert r['EquilibriumPassed'][0]>.5
r,_=V.run(best,months=960,initial_overrides={'Potential':95000,'Subscribers':5000,'Quality':.55});report['perturbed_initial_state']=V.scalars(r);assert r['EquilibriumPassed'][0]>.5
(base/'refinement_results.json').write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report,indent=2),flush=True)

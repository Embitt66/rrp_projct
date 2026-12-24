"""Independent numerical verifier. Equations are read from the ALP, not duplicated.
Requires Python 3 and numpy. Run from this directory: python verify_model.py
"""
from pathlib import Path
from xml.dom import minidom as M
import re, json, csv, argparse, time, math, types
import numpy as np
BASE=Path(__file__).resolve().parent
FILE=BASE/'SubscriptionPricingComplete.alp'
def ch(n,k):return next(e for e in n.childNodes if e.nodeType==e.ELEMENT_NODE and e.tagName==k)
def has(n,k):return any(e.nodeType==e.ELEMENT_NODE and e.tagName==k for e in n.childNodes)
def value(n,k):return ''.join(e.data for e in ch(n,k).childNodes if e.nodeType in (e.TEXT_NODE,e.CDATA_SECTION_NODE))
d=M.parse(str(FILE));main=d.getElementsByTagName('ActiveObjectClass')[0];vs=ch(main,'Variables');v={value(n,'Name'):n for n in vs.getElementsByTagName('Variable')}
stocks=[k for k,n in v.items() if n.getAttribute('Class')=='StockVariable'];parameters=[k for k,n in v.items() if n.getAttribute('Class')=='Parameter'];names=set(v)
def deps(expr):return set(re.findall(r'\b[A-Za-z_]\w*\b',expr)) & names
def py(expr):
 # Project expressions have one outermost ternary and conjunctions of comparisons.
 if '?' in expr:
  cond,rest=expr.split('?',1);a,b=rest.split(':',1);return 'np.where('+py(cond)+','+py(a)+','+py(b)+')'
 if '&&' in expr:return '('+' & '.join('('+py(x)+')' for x in expr.split('&&'))+')'
 if '||' in expr:return '('+' | '.join('('+py(x)+')' for x in expr.split('||'))+')'
 for a,b in [('Math.min','np.minimum'),('Math.max','np.maximum'),('Math.abs','np.abs'),('Math.exp','np.exp'),('Double.isFinite','np.isfinite'),('time()','t')]:expr=expr.replace(a,b)
 return expr.strip()
def expression(n):
 p=ch(n,'Properties')
 if n.getAttribute('Class')=='Parameter':return value(ch(p,'DefaultValue'),'Code')
 return value(p,'Value' if p.getAttribute('Constant')=='true' else 'Formula')
def make_equations():
 lines=['def calculate(t, state, params):']
 for i,k in enumerate(stocks):lines.append(f'    {k} = state[{i}]')
 for k in parameters:lines.append(f'    {k} = params[{k!r}]')
 pending={k:expression(n) for k,n in v.items() if k not in stocks and k not in parameters}
 available=set(stocks+parameters)
 while pending:
  ready=[k for k,e in pending.items() if deps(e)<=available]
  if not ready:raise AssertionError('Algebraic cycle: '+str(pending))
  for k in ready:lines.append(f'    {k} = {py(pending.pop(k))}');available.add(k)
 expressions=[value(ch(v[k],'Properties'),'Expression') for k in stocks]
 metrics=['InputsOK','Operating','Bankrupt','NetResult','Profit','IncomeFlow','DevelopmentBudget','AdBudget','QualBudget','Quality','Subscribers','EquilibriumResidual','EquilibriumPassed','PopulationBalanceError','FinancialIdentityError','UnpaidObligations','CashBalance','EquilibriumConfidence','EquilibriumCandidate']
 lines.append('    return np.array(['+', '.join(map(py,expressions))+']), np.array(['+', '.join(metrics)+'])')
 code='\n'.join(lines);env={'np':np};exec(code,env);return env['calculate'],metrics,code
calculate,metrics,code=make_equations();mi={k:i for i,k in enumerate(metrics)}
scalar_env={'np':types.SimpleNamespace(minimum=min,maximum=max,abs=abs,exp=math.exp,isfinite=math.isfinite,where=lambda cond,a,b:a if cond else b,array=np.array)}
exec(code,scalar_env);calculate_scalar=scalar_env['calculate']
(BASE/'translated_equations.py').write_text('import numpy as np\n'+code+'\n',encoding='utf-8')
def run(overrides=None,months=480,dt=.01,initial_overrides=None,keep_trace=False):
 overrides=overrides or {};N=max([np.asarray(x).size for x in overrides.values()]+[1]);shape=(N,)
 params={k:np.broadcast_to(np.asarray(overrides.get(k,float(expression(v[k]))),dtype=float),shape).copy() for k in parameters}
 scalar_params={k:float(x[0]) for k,x in params.items()}
 state=np.zeros((len(stocks),N));initial_env={'np':np,**params}
 for k,n in v.items():
  if k not in stocks and k not in parameters and ch(n,'Properties').getAttribute('Constant')=='true':initial_env[k]=float(expression(n))
 for i,k in enumerate(stocks):state[i]=eval(py(value(ch(v[k],'Properties'),'InitialValue')),{'np':np},initial_env)
 for k,x in (initial_overrides or {}).items():state[stocks.index(k)]=x
 peak=np.zeros(N);mincash=state[stocks.index('CashBalance')].copy();first_default=np.full(N,np.nan);first_eq=np.full(N,np.nan);trace=[]
 for step in range(round(months/dt)):
  t=step*dt
  if N==1:
   deriv,m=calculate_scalar(t,state[:,0].tolist(),scalar_params);deriv=deriv[:,None];m=m[:,None]
  else:deriv,m=calculate(t,state,params)
  state+=dt*deriv
  peak=np.maximum(peak,state[stocks.index('UnpaidObligations')]);mincash=np.minimum(mincash,state[stocks.index('CashBalance')])
  bankrupt=state[stocks.index('UnpaidObligations')]>=params['DebtLimit']*(1-1e-13)
  first_default=np.where(np.isnan(first_default)&bankrupt,(step+1)*dt,first_default)
  first_eq=np.where(np.isnan(first_eq)&(m[mi['EquilibriumPassed']]>.5),t,first_eq)
  if step % max(1,round(1/dt))==0:
   assert np.all(np.isfinite(state))
   nonnegative=[i for i,k in enumerate(stocks) if k!='CumulativeProfit'];assert np.min(state[nonnegative])>=-1e-5
   assert np.max(state[stocks.index('Quality')])<=1+1e-8
   assert np.max(m[mi['PopulationBalanceError']])<1e-5
   assert np.max(m[mi['FinancialIdentityError']])<.1
   if keep_trace:trace.append([round(t,4)]+[float(x[0]) for x in m])
 _,m=calculate(months,state,params)
 result={k:m[i].copy() for i,k in enumerate(metrics)}
 result.update(peak_debt=peak,min_cash=mincash,first_bankruptcy=first_default,first_equilibrium=first_eq)
 result.update({k:params[k] for k in parameters})
 if keep_trace:
  with (BASE/'winner_trajectory.csv').open('w',newline='',encoding='utf-8-sig') as f:w=csv.writer(f);w.writerow(['month']+metrics);w.writerows(trace+[[months]+[float(x[0]) for x in m]])
 return result,state

def structural_checks():
 assert not d.getElementsByTagName('Event') and not d.getElementsByTagName('DynamicEvent')
 assert not d.getElementsByTagName('Events') and not d.getElementsByTagName('DynamicEvents')
 assert '0.001' not in value(ch(v['OperatingObligations'],'Properties'),'Formula')
 ids={value(n,'Id'):k for k,n in v.items()};assert len(ids)==len(v)
 # Actual SD pipe topology agrees algebraically with written stock equations.
 balance={k:[] for k in stocks}
 for name,n in v.items():
  if n.getAttribute('Class')!='Flow':continue
  p=ch(n,'Properties')
  if p.hasAttribute('SourceId'):balance[ids[p.getAttribute('SourceId')]].append((-1,name))
  if p.hasAttribute('TargetId'):balance[ids[p.getAttribute('TargetId')]].append((1,name))
 # Stock expressions use only signed flow sums in this model.
 for k in stocks:
  expr=value(ch(v[k],'Properties'),'Expression');env={name:i+1.123 for i,name in enumerate(v)}
  assert abs(eval(expr,{'__builtins__':{}},env)-sum(sign*env[name] for sign,name in balance[k]))<1e-8,k
 links={(n.getAttribute('SourceId'),n.getAttribute('TargetId')) for n in ch(main,'Dependences').getElementsByTagName('Link')}
 for k,n in v.items():
  p=ch(n,'Properties');expr=' '.join(value(p,t) for t in ['Formula','Expression','InitialValue'] if has(p,t))
  for dep in deps(expr):assert (value(v[dep],'Id'),value(n,'Id')) in links,(dep,k)
 return dict(events=0,variables=len(v),stocks=len(stocks),links=len(links),flow_topology='passed',dependencies='passed')
def scalars(r):return {k:(float(x[0]) if math.isfinite(float(x[0])) else None) for k,x in r.items()}
def main_run():
 start=time.time();report={'structure':structural_checks()}
 # Search exactly the same grid as JointSweep in AnyLogic.
 price,ad,invest=np.meshgrid(np.arange(10,51,2),np.arange(0,11)/10,np.arange(0,6)/10,indexing='ij')
 overrides={'Price':price.ravel(),'AdShare':ad.ravel(),'InvestmentShare':invest.ravel()}
 result,_=run(overrides)
 keys=list(result)
 with (BASE/'joint_sweep.csv').open('w',newline='',encoding='utf-8-sig') as f:
  w=csv.writer(f);w.writerow(keys)
  for j in range(price.size):w.writerow([float(result[k][j]) for k in keys])
 feasible=(result['Operating']>.5)&(result['EquilibriumPassed']>.5)&(result['NetResult']>=0)&(result['Profit']>0)
 report['grid']={'runs':int(price.size),'feasible':int(np.sum(feasible)),'months':480,'step':.01}
 assert np.any(feasible),'No feasible equilibrium scenario in search grid'
 winner=int(np.argmax(np.where(feasible,result['Profit'],-np.inf)))
 best={k:float(result[k][winner]) for k in ['Price','AdShare','InvestmentShare']};report['best_grid_parameters']=best
 for dt in [.01,.001]:
  r,_=run(best,dt=dt,keep_trace=dt==.001);report['winner_dt_'+str(dt)]=scalars(r)
  assert r['EquilibriumPassed'][0]>.5
 r,_=run(best,months=960,dt=.01);report['winner_960_months']=scalars(r);assert r['EquilibriumPassed'][0]>.5
 r,_=run(best,months=960,dt=.01,initial_overrides={'Potential':95000,'Subscribers':5000,'Quality':.55});report['perturbed_initial_state']=scalars(r);assert r['EquilibriumPassed'][0]>.5
 base,_=run({'Price':15,'AdShare':.6,'InvestmentShare':.3},dt=.01);report['baseline']=scalars(base)
 edge,_=run({'Price':np.array([-1,0,np.nan,np.inf,15]),'InitialCapital':np.zeros(5)},months=24)
 assert np.all(edge['Operating'][:4]==0) and np.all(edge['InputsOK'][:4]==0)
 assert edge['Bankrupt'][4]>.5
 report['invalid_price_and_zero_capital']='passed'
 for name,bad in [('AdShare',1.1),('AdShare',-.1),('InvestmentShare',1.1),('InvestmentShare',np.nan)]:
  r,_=run({name:bad},months=.01);assert r['InputsOK'][0]==0
 report['invalid_shares']='passed'
 report['seconds']=round(time.time()-start,2)
 (BASE/'verification_results.json').write_text(json.dumps(report,indent=2,ensure_ascii=False,allow_nan=False),encoding='utf-8')
 print(json.dumps(report,indent=2,ensure_ascii=True),flush=True)
if __name__=='__main__':main_run()



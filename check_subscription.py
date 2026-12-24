from pathlib import Path
from xml.dom import minidom as M
import math,re,json
from fix_subscription import child,val
D=M.parse(r'D:\rrp_project\SubscriptionPricing_fixed.alp'); vs=D.getElementsByTagName('ActiveObjectClass')[0].getElementsByTagName('Variables')[0]
v={val(n,'Name'):n for n in vs.getElementsByTagName('Variable')}
def run(price,capital,months=60,dt=.01):
 state={}; minimum=capital; peakdebt=0
 def evaluate(name,cache):
  if name in cache:return cache[name]
  if name in state:return state[name]
  if name=='Price':return price
  if name=='InitialCapital':return capital
  if name=='ValidatedPrice':
   if not math.isfinite(price) or price<=0:raise ValueError('invalid price')
   return price
  n=v[name];p=child(n,'Properties')
  if n.getAttribute('Class')=='Parameter':return 15
  if n.getAttribute('Class')=='StockVariable':expr=val(p,'InitialValue')
  else:expr=val(p,'Value' if p.getAttribute('Constant')=='true' else 'Formula')
  expr=expr.replace('Math.min','min').replace('Math.max','max').replace('Math.exp','exp')
  env={'min':min,'max':max,'exp':math.exp}
  for dep in set(re.findall(r'\b[A-Za-z_]\w*\b',expr)) & v.keys():env[dep]=evaluate(dep,cache)
  result=eval(expr,{'__builtins__':{}},env);cache[name]=result;return result
 stocks=[k for k,n in v.items() if n.getAttribute('Class')=='StockVariable']
 for k in stocks:state[k]=evaluate(k,{})
 for i in range(round(months/dt)):
  cache={};delta={}
  for k in stocks:
   expr=val(child(v[k],'Properties'),'Expression');env={dep:evaluate(dep,cache) for dep in set(re.findall(r'\b[A-Za-z_]\w*\b',expr)) & v.keys()};delta[k]=eval(expr,{'__builtins__':{}},env)
  for k in stocks:state[k]+=dt*delta[k]
  assert all(math.isfinite(x) and x>=-1e-6 for x in state.values()),state
  assert 0<=state['Quality']<=1
  assert abs(sum(state[k] for k in ['Potential','Subscribers','FormerUsers','LostUsers'])-100000)<1e-5
  minimum=min(minimum,state['CashBalance']);peakdebt=max(peakdebt,state['UnpaidObligations'])
 return dict(price=price,capital=capital,min_cash=round(minimum,2),peak_debt=round(peakdebt,2),final_subscribers=round(state['Subscribers'],2),final_quality=round(state['Quality'],4))
results=[run(p,c) for p,c in [(15,4000000),(15,0),(1,100000),(100,4000000)]]
for p in [-1,0,float('nan'),float('inf')]:
 try:run(p,0,.01)
 except ValueError:pass
 else:raise AssertionError('price accepted')
Path(r'D:\rrp_project\SubscriptionPricing_checks.json').write_text(json.dumps(results,indent=2),encoding='utf-8');print(json.dumps(results,indent=2))

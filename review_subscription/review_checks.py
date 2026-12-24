import csv,json,math
from pathlib import Path
base=Path(r'D:\rrp_project\review_subscription')
rows=list(csv.DictReader((base/'SubscriptionPricingFixed.csv').open(encoding='utf-8-sig'),delimiter=';'))
print('CSV rows:',len(rows))
for experiment in ['PriceSweep','CapitalSweep']:
 rs=[r for r in rows if r['Эксперимент']==experiment]; valid=[r for r in rs if r['Состояние']!='Банкротство'];best=max(valid,key=lambda r:float(r['Результат ($)'].replace(',','.')));print('CSV best',experiment,best)
def run(price=15,capital=4e6,dt=.001,T=60):
 p,s,f,e,l,c,q,debt=1e5,0.,0.,0.,0.,capital,.5,0.
 peak=0;default=None;payback=None;integral=0;mincash=c
 for i in range(round(T/dt)):
  on=debt<350000*(1-1e-13)
  inc=on*price*s; avail=inc+on*max(0,c)
  ob=min(350000+3*s,avail+max(0,350000-debt)/.001) if on else 0
  paid=min(ob,avail); repay=min(max(0,debt),max(0,avail-paid)); dev=min(50000+inc*.3,max(0,avail-paid-repay))
  ad=dev*.6;qual=dev*.4
  new=on*p*q*math.exp(1-price/30)*(.01*ad/(ad+5000)+.15*s/1e5)
  churn=on*s*min(1,.025*(1.5-q)*math.exp(min(price/30-1,50)))
  ret=on*f/6;exit=on*e/12;up=on*(1-q)*qual/(qual+100000)/3;down=on*q/36
  p+=dt*(ret-new);s+=dt*(new-churn);f+=dt*(.7*churn-ret);e+=dt*(.3*churn-exit);l+=dt*exit
  c+=dt*(inc-paid-repay-dev);q+=dt*(up-down);debt+=dt*(ob-paid-repay);integral+=dt*(inc-ob-dev)
  peak=max(peak,debt);mincash=min(mincash,c)
  assert min(p,s,f,e,l,c,q,debt)>-1e-5 and q<=1+1e-10
  assert abs(p+s+f+e+l-1e5)<1e-5
  assert abs(c-debt-capital-integral)<.01
  if default is None and debt>=350000*(1-1e-13):default=(i+1)*dt
  if payback is None and i>0 and c-debt-capital>=0:payback=(i+1)*dt
 return dict(price=price,capital=capital,dt=dt,months=T,result=c-debt-capital,subscribers=s,quality=q,peak_debt=peak,bankruptcy=default,payback=payback,min_cash=mincash,lost=l)
res=[run(),run(26.2),run(73),run(dt=.0005),run(26.2,dt=.0005),run(15,T=600)]
print(json.dumps(res,indent=2));(base/'independent_checks.json').write_text(json.dumps(res,indent=2),encoding='utf-8')

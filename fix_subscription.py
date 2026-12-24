from pathlib import Path
from xml.dom import minidom as M
import re, copy
src=Path(r'C:\Users\nikit\Downloads\Telegram Desktop\SubscriptionPricing.alp')
out=Path(r'D:\rrp_project\SubscriptionPricing_fixed.alp')
d=M.parse(str(src)); main=d.getElementsByTagName('ActiveObjectClass')[0]
vs=main.getElementsByTagName('Variables')[0]
def child(n,k): return next(x for x in n.childNodes if x.nodeType==x.ELEMENT_NODE and x.tagName==k)
def val(n,k): return ''.join(x.data for x in child(n,k).childNodes if x.nodeType in (x.TEXT_NODE,x.CDATA_SECTION_NODE))
def put(n,k,s):
 e=child(n,k)
 for x in list(e.childNodes): e.removeChild(x)
 e.appendChild(d.createCDATASection(str(s)))
v={val(n,'Name'):n for n in vs.getElementsByTagName('Variable')}
uid=1800000000000
def ident():
 global uid
 uid+=1; return str(uid)
def clone(name,template,x,y):
 n=v[template].cloneNode(True); put(n,'Id',ident()); put(n,'Name',name); put(n,'X',x); put(n,'Y',y); vs.appendChild(n); v[name]=n; return n
def aux(name,formula=None,value=0):
 i=len(v); n=clone(name,'RefPrice' if formula is None else 'OpCosts',100+(i%6)*210,930+(i//6-4)*100)
 p=child(n,'Properties'); put(p,'Value',value); put(p,'Formula',formula or '0'); return n
def formula(name,s): put(child(v[name],'Properties'),'Formula',s)
def stock(name,initial,expr,x,y):
 n=clone(name,'CashBalance',x,y); p=child(n,'Properties'); put(p,'InitialValue',initial); put(p,'Expression',expr); return n
def flow(name,expr,source=None,target=None):
 n=clone(name,'ExpensesFlow',int(val(v[source or target],'X')),int(val(v[source or target],'Y'))); p=child(n,'Properties')
 for a in ('SourceId','TargetId'):
  if p.hasAttribute(a): p.removeAttribute(a)
 if source:p.setAttribute('SourceId',val(v[source],'Id'))
 if target:p.setAttribute('TargetId',val(v[target],'Id'))
 put(p,'Formula',expr)
 pts=child(p,'Points')
 sx=int(val(n,'X')); sy=int(val(n,'Y')); tx=int(val(v[target],'X')) if target else sx+140; ty=int(val(v[target],'Y')) if target else sy
 coords=[(0,0),((tx-sx)//2,(ty-sy)//2),(tx-sx,ty-sy)]
 for pt,(x,y) in zip(pts.getElementsByTagName('Point'),coords):put(pt,'X',x);put(pt,'Y',y)
 return n
for name,value in [('InitialCapital',4000000),('LiquidityHorizon',1),('InitialQuality',0.5),('QualityInvestmentScale',100000),('QualityDevelopmentTime',3),('QualityLifetime',36),('ReturnDelay',6),('ReturnFraction',0.7),('PermanentExitDelay',12)]:aux(name,value=value)
guard='((java.util.function.DoubleSupplier) () -> { if (!Double.isFinite(Price) || Price <= 0) throw new IllegalArgumentException("Price must be finite and greater than zero"); return Price; }).getAsDouble()'
aux('ValidatedPrice',guard)
for name in ['Attractiveness','Churn','IncomeFlow']:
 formula(name,re.sub(r'\bPrice\b','ValidatedPrice',val(child(v[name],'Properties'),'Formula')))
aux('AvailableFunds','IncomeFlow + Math.max(0, CashBalance) / LiquidityHorizon')
aux('OperatingObligations','FixedCosts + OpCosts')
aux('PaidOperatingCosts','Math.min(OperatingObligations, AvailableFunds)')
aux('UnpaidOperatingCosts','OperatingObligations - PaidOperatingCosts')
stock('UnpaidObligations',0,'UnpaidAccrual - DebtRepayment',1000,880)
flow('UnpaidAccrual','UnpaidOperatingCosts',target='UnpaidObligations')
flow('DebtRepayment','Math.min(Math.max(0, UnpaidObligations) / LiquidityHorizon, Math.max(0, AvailableFunds - PaidOperatingCosts))',source='UnpaidObligations')
formula('DevelopmentBudget','Math.min(BaseDevBudget + IncomeFlow * InvestmentShare, Math.max(0, AvailableFunds - PaidOperatingCosts - DebtRepayment))')
aux('AccruedExpenses','OperatingObligations + DevelopmentBudget')
aux('Profit','IncomeFlow - AccruedExpenses')
formula('ExpensesFlow','PaidOperatingCosts + DebtRepayment + DevelopmentBudget')
put(child(v['CashBalance'],'Properties'),'InitialValue','InitialCapital')
# Convert quality into a stock, preserving its ID and all existing references.
n=v['Quality']; p=child(n,'Properties'); n.setAttribute('Class','StockVariable')
new=child(v['CashBalance'],'Properties').cloneNode(True); n.replaceChild(new,p)
put(new,'InitialValue','InitialQuality'); put(new,'Expression','QualityImprovement - QualityDecay')
flow('QualityImprovement','(1 - Quality) * QualBudget / (QualBudget + QualityInvestmentScale) / QualityDevelopmentTime',target='Quality')
flow('QualityDecay','Quality / QualityLifetime',source='Quality')
stock('FormerUsers',0,'Churn - ReturningUsers - PermanentExit',650,380)
stock('LostUsers',0,'PermanentExit',900,380)
put(child(v['Potential'],'Properties'),'Expression','ReturningUsers - NewUsers')
p=child(v['Churn'],'Properties'); p.setAttribute('TargetId',val(v['FormerUsers'],'Id'))
# Redraw churn from Subscribers down to FormerUsers.
put(v['Churn'],'X',650);put(v['Churn'],'Y',150)
for pt,(x,y) in zip(child(p,'Points').getElementsByTagName('Point'),[(0,0),(0,115),(0,230)]):put(pt,'X',x);put(pt,'Y',y)
flow('ReturningUsers','FormerUsers * ReturnFraction / ReturnDelay',source='FormerUsers',target='Potential')
flow('PermanentExit','FormerUsers * (1 - ReturnFraction) / PermanentExitDelay',source='FormerUsers',target='LostUsers')
# Rebuild information links from actual expressions, including all added dependencies.
deps=child(main,'Dependences'); template=deps.getElementsByTagName('Link')[0].cloneNode(True)
for e in list(deps.childNodes):deps.removeChild(e)
for name,n in v.items():
 p=child(n,'Properties'); expr=' '.join(val(p,k) for k in ('Formula','Expression','InitialValue') if any(e.nodeType==e.ELEMENT_NODE and e.tagName==k for e in p.childNodes))
 for dep in sorted(set(re.findall(r'\b[A-Za-z_]\w*\b',expr)) & v.keys()):
  link=template.cloneNode(True);link.setAttribute('SourceId',val(v[dep],'Id'));link.setAttribute('TargetId',val(n,'Id'));put(link,'Id',ident());put(link,'Name',dep+' - '+name);deps.appendChild(link)
plots={val(n,'Name'):n for n in main.getElementsByTagName('TimePlot')}
plot=plots['flowsPlot']; series=plot.getElementsByTagName('DatasetExpression')
put(series[0],'Title','Выручка, $/мес');put(series[1],'Title','Фактические платежи, $/мес')
for expression,title,color in [('Profit','Прибыль по начислению, $/мес',-16776961),('AccruedExpenses','Начисленные расходы, $/мес',-65281)]:
 n=series[0].cloneNode(True);put(n,'Id',ident());put(n,'Title',title);put(n,'Expression',expression+'DS');put(n,'Expression2',expression);put(n,'Color',color);plot.appendChild(n)
for n in d.getElementsByTagName('Text'):
 if any(e.nodeType==e.ELEMENT_NODE and e.tagName=='Name' for e in n.childNodes) and val(n,'Name')=='priceHintLabel':put(n,'Text','Цена должна быть конечным числом > 0. Некорректная цена блокирует расчёт. Стартовый капитал: 4 млн $.')
# Validate on the experiment parameter path as well.
param=d.getElementsByTagName('ParameterValue')[0]
put(param,'Code',guard.replace('Price','priceInput'))
out.write_bytes(d.toxml(encoding='UTF-8'))
check=M.parse(str(out)); ids=[val(n,'Id') for n in check.getElementsByTagName('Variable')]; assert len(ids)==len(set(ids))
assert not check.getElementsByTagName('Event')
print(out);print('XML parsed; variables:',len(v),'information links:',len(deps.getElementsByTagName('Link')))

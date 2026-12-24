from pathlib import Path
from xml.dom import minidom as M
import re
BASE=Path(r'D:\rrp_project\SubscriptionPricingComplete')
SRC=Path(r'D:\rrp_project\review_subscription\SubscriptionPricingFixed.alp')
d=M.parse(str(SRC));main=d.getElementsByTagName('ActiveObjectClass')[0]
def ch(n,k):return next(e for e in n.childNodes if e.nodeType==e.ELEMENT_NODE and e.tagName==k)
def has(n,k):return any(e.nodeType==e.ELEMENT_NODE and e.tagName==k for e in n.childNodes)
def value(n,k):return ''.join(e.data for e in ch(n,k).childNodes if e.nodeType in (e.TEXT_NODE,e.CDATA_SECTION_NODE))
def put(n,k,s):
 if has(n,k):e=ch(n,k)
 else:e=d.createElement(k);n.appendChild(e)
 for c in list(e.childNodes):e.removeChild(c)
 e.appendChild(d.createCDATASection(str(s)))
uid=1820000000000
def new_id():
 global uid
 uid+=1;return str(uid)
def fresh(n):
 # IDs of contained objects are definitions; references to Main parameters in experiments stay unchanged.
 for e in n.getElementsByTagName('Id'): 
  for c in list(e.childNodes):e.removeChild(c)
  e.appendChild(d.createCDATASection(new_id()))
 return n
vs=ch(main,'Variables');v={value(n,'Name'):n for n in vs.getElementsByTagName('Variable')}
for name in ['firstPayback','firstDefault']:
 vs.removeChild(v.pop(name))
for tag in ['Events','DynamicEvents']:
 for n in list(main.getElementsByTagName(tag)):n.parentNode.removeChild(n)
def formula(name,s):put(ch(v[name],'Properties'),'Formula',s)
def aux(name,expr=None,constant=0):
 n=fresh(v['RefPrice' if expr is None else 'OpCosts'].cloneNode(True));put(n,'Name',name);i=len(v)-53;put(n,'X',100+(i%7)*210);put(n,'Y',1430+(i//7)*110)
 p=ch(n,'Properties');put(p,'Formula',expr or '0');put(p,'Value',constant);vs.appendChild(n);v[name]=n;return n
def stock(name,initial,expr):
 n=fresh(v['CashBalance'].cloneNode(True));put(n,'Name',name);i=len(v)-53;put(n,'X',100+(i%7)*210);put(n,'Y',1430+(i//7)*110);p=ch(n,'Properties');put(p,'InitialValue',initial);put(p,'Expression',expr);vs.appendChild(n);v[name]=n;return n
def flow(name,expr,source=None,target=None):
 n=fresh(v['ExpensesFlow'].cloneNode(True));put(n,'Name',name);ref=v[source or target];put(n,'X',value(ref,'X'));put(n,'Y',value(ref,'Y'));p=ch(n,'Properties')
 for a in ('SourceId','TargetId'):
  if p.hasAttribute(a):p.removeAttribute(a)
 if source:p.setAttribute('SourceId',value(v[source],'Id'))
 if target:p.setAttribute('TargetId',value(v[target],'Id'))
 put(p,'Formula',expr);sx=int(value(n,'X'));sy=int(value(n,'Y'));tx=int(value(v[target],'X')) if target else sx+140;ty=int(value(v[target],'Y')) if target else sy
 for pt,(x,y) in zip(ch(p,'Points').getElementsByTagName('Point'),[(0,0),((tx-sx)//2,(ty-sy)//2),(tx-sx,ty-sy)]):put(pt,'X',x);put(pt,'Y',y)
 vs.appendChild(n);v[name]=n;return n
# Turn both decision shares into actual experiment parameters, preserving their IDs.
for name in ['AdShare','InvestmentShare']:
 n=v[name];old=ch(n,'Properties');default=value(old,'Value');new=ch(v['Price'],'Properties').cloneNode(True);fresh(new);put(ch(new,'DefaultValue'),'Code',default);put(ch(new,'ParameterEditor'),'Label',name);put(ch(new,'ParameterEditor'),'MinSliderValue',0);put(ch(new,'ParameterEditor'),'MaxSliderValue',1);n.replaceChild(new,old);n.setAttribute('Class','Parameter')
aux('MarketReplacementTime',constant=24)
aux('InitialSubscribers',constant=0)
put(ch(v['Potential'],'Properties'),'InitialValue','MarketSize - InitialSubscribers')
put(ch(v['Subscribers'],'Properties'),'InitialValue','InitialSubscribers')
flow('MarketReplacement','Operating * LostUsers / MarketReplacementTime',source='LostUsers',target='Potential')
put(ch(v['LostUsers'],'Properties'),'Expression','PermanentExit - MarketReplacement')
put(ch(v['Potential'],'Properties'),'Expression','ReturningUsers + MarketReplacement - NewUsers')
# Obligations are recognised in full. Crossing the debt limit freezes the endpoint;
# there is no clipping of accrued cost and no dependency on the integration step.
formula('OperatingObligations','Operating * (FixedCosts + OpCosts)')
formula('InputsOK','ValidatedPrice > 0 && Double.isFinite(InitialCapital) && InitialCapital >= 0 && Double.isFinite(DebtLimit) && DebtLimit > 0 && Double.isFinite(AdShare) && AdShare >= 0 && AdShare <= 1 && Double.isFinite(InvestmentShare) && InvestmentShare >= 0 && InvestmentShare <= 1 && MarketSize > 0 && RefPrice > 0 && LiquidityHorizon > 0 && QualityInvestmentScale > 0 && QualityDevelopmentTime > 0 && QualityLifetime > 0 && ReturnDelay > 0 && PermanentExitDelay > 0 && MarketReplacementTime > 0 && ReturnFraction >= 0 && ReturnFraction <= 1 && InitialQuality >= 0 && InitialQuality <= 1 && InitialSubscribers >= 0 && InitialSubscribers <= MarketSize ? 1.0 : 0.0')
for name,constant in [('PopulationTolerance',1e-6),('QualityTolerance',1e-6),('DebtDriftTolerance',1),('BudgetTolerance',1e-5),('EquilibriumFilterTime',6),('EquilibriumConfidenceThreshold',.99)]:aux(name,constant=constant)
aux('PotentialDrift','ReturningUsers + MarketReplacement - NewUsers')
aux('SubscriberDrift','NewUsers - TotalChurn')
aux('FormerDrift','Churn - ReturningUsers')
aux('PendingDrift','Leaving - PermanentExit')
aux('LostDrift','PermanentExit - MarketReplacement')
aux('QualityDrift','QualityImprovement - QualityDecay')
aux('DebtDrift','UnpaidAccrual - DebtRepayment')
stock('SmoothedDevelopmentBudget','BaseDevBudget','BudgetTracking')
flow('BudgetTracking','(DevelopmentBudget - SmoothedDevelopmentBudget) / EquilibriumFilterTime',target='SmoothedDevelopmentBudget')
aux('PopulationResidual','Math.max(Math.abs(PotentialDrift), Math.max(Math.abs(SubscriberDrift), Math.max(Math.abs(FormerDrift), Math.max(Math.abs(PendingDrift), Math.abs(LostDrift))))) / (MarketSize * PopulationTolerance)')
aux('QualityResidual','Math.abs(QualityDrift) / QualityTolerance')
aux('DebtResidual','Math.abs(DebtDrift) / DebtDriftTolerance')
aux('BudgetResidual','Math.abs(DevelopmentBudget - SmoothedDevelopmentBudget) / (Math.max(1.0, DevelopmentBudget) * BudgetTolerance)')
aux('EquilibriumResidual','Math.max(PopulationResidual, Math.max(QualityResidual, Math.max(DebtResidual, BudgetResidual)))')
aux('EquilibriumCandidate','Operating > 0.5 && Subscribers > 1 && Profit > 0 && EquilibriumResidual <= 1.0 ? 1.0 : 0.0')
stock('EquilibriumConfidence',0,'ConfidenceChange')
flow('ConfidenceChange','(EquilibriumCandidate - EquilibriumConfidence) / EquilibriumFilterTime',target='EquilibriumConfidence')
aux('EquilibriumPassed','EquilibriumCandidate > 0.5 && EquilibriumConfidence >= EquilibriumConfidenceThreshold ? 1.0 : 0.0')
stock('CumulativeProfit',0,'ProfitAccumulation')
flow('ProfitAccumulation','Profit',target='CumulativeProfit')
aux('PopulationBalanceError','Math.abs(Potential + Subscribers + FormerUsers + PendingExit + LostUsers - MarketSize)')
aux('FinancialIdentityError','Math.abs(NetResult - CumulativeProfit)')
aux('EquilibriumScore','EquilibriumPassed > 0.5 && NetResult >= 0 ? Profit : -1e100')
aux('ValidatedAdShare','Double.isFinite(AdShare) && AdShare >= 0 && AdShare <= 1 ? AdShare : 0.0')
aux('ValidatedInvestmentShare','Double.isFinite(InvestmentShare) && InvestmentShare >= 0 && InvestmentShare <= 1 ? InvestmentShare : 0.0')
formula('AdBudget','DevelopmentBudget * ValidatedAdShare')
formula('QualBudget','DevelopmentBudget * (1 - ValidatedAdShare)')
formula('DevelopmentBudget','Math.min(BaseDevBudget + IncomeFlow * ValidatedInvestmentShare, Math.max(0, AvailableFunds - PaidOperatingCosts - DebtRepayment))')
# Rebuild all information links.
deps=ch(main,'Dependences');tmpl=deps.getElementsByTagName('Link')[0].cloneNode(True)
for e in list(deps.childNodes):deps.removeChild(e)
for name,n in v.items():
 p=ch(n,'Properties');expr=' '.join(value(p,k) for k in ['Formula','Expression','InitialValue'] if has(p,k))
 for dep in sorted(set(re.findall(r'\b[A-Za-z_]\w*\b',expr)) & v.keys()):
  link=tmpl.cloneNode(True);link.setAttribute('SourceId',value(v[dep],'Id'));link.setAttribute('TargetId',value(n,'Id'));put(link,'Id',new_id());put(link,'Name',dep+' - '+name);direction=ch(link,'Direction');put(direction,'X',int(value(n,'X'))-int(value(v[dep],'X')));put(direction,'Y',int(value(n,'Y'))-int(value(v[dep],'Y')));deps.appendChild(link)
# Presentation uses standard auto-updated plots; no user-created events.
for n in main.getElementsByTagName('Text'):
 if has(n,'Name') and value(n,'Name')=='runStatus':put(n,'Text','SD-модель: цена, расходы и операционное равновесие. Горизонт задаётся экспериментом.')
 if has(n,'Name') and value(n,'Name')=='runTotals':put(n,'Text','Равновесие: невязка ≤ 1; подтверждение ≥ 0,99. Графики в третьем ряду.')
plots={value(n,'Name'):n for n in main.getElementsByTagName('TimePlot')}
for n in plots.values():put(n,'TimeWindowExpression',480);put(n,'SamplesToKeep',2000)
plot=fresh(next(iter(plots.values())).cloneNode(True));put(plot,'Name','equilibriumPlot');put(plot,'X',24);put(plot,'Y',551)
series=plot.getElementsByTagName('DatasetExpression');series_template=series[0].cloneNode(True)
for n in list(series):plot.removeChild(n)
for i,(expr,title,color) in enumerate([('EquilibriumResidual','Невязка: норма ≤ 1',-16776961),('1.0','Порог невязки: 1',-3243466)]):
 n=fresh(series_template.cloneNode(True));put(n,'Title',title);put(n,'Expression','equilibriumSeries'+str(i));put(n,'Expression2',expr);plot.appendChild(n)
put(plot,'VerScaleType','AUTO');ch(ch(ch(main,'Presentation'),'Level'),'Presentation').appendChild(plot)
flags=fresh(plot.cloneNode(True));put(flags,'Name','equilibriumStatusPlot');put(flags,'X',554)
for n in list(flags.getElementsByTagName('DatasetExpression')):flags.removeChild(n)
for i,(expr,title,color) in enumerate([('EquilibriumConfidence','Подтверждение: порог 0,99',-15438432),('EquilibriumPassed','Равновесие подтверждено: 1',-16776961),('Bankrupt','Банкротство: 1',-3243466)]):
 n=fresh(series_template.cloneNode(True));put(n,'Title',title);put(n,'Expression','equilibriumStatusSeries'+str(i));put(n,'Expression2',expr);put(n,'Color',color);flags.appendChild(n)
ch(ch(ch(main,'Presentation'),'Level'),'Presentation').appendChild(flags)
for n in v.values():put(n,'Y',int(value(n,'Y'))+350)
put(ch(ch(d.documentElement,'Model'),'Frame'),'Width',1650)
put(ch(ch(d.documentElement,'Model'),'Frame'),'Height',950)
# Parameter variation: 21 prices * 11 ad allocations * 6 reinvestment shares = 1386.
experiments=ch(ch(d.documentElement,'Model'),'Experiments');sim=ch(experiments,'SimulationExperiment');old_sweeps=list(experiments.getElementsByTagName('ParamVariationExperiment'));joint=old_sweeps[0]
for n in old_sweeps[1:]:experiments.removeChild(n)
put(joint,'Name','JointSweep');put(joint,'NumberOfRuns',1386)
for n in list(joint.childNodes):
 if n.nodeType==n.ELEMENT_NODE and n.tagName in ['FreeformParamValue','RangeVariationParamValue']:joint.removeChild(n)
def range_param(name,start,stop,step):
 n=d.createElement('RangeVariationParamValue');put(n,'Id',value(v[name],'Id'));put(n,'Type','RANGE')
 for tag,x in [('From',start),('To',stop),('Step',step)]:
  e=d.createElement(tag);e.setAttribute('Class','CodeValue');put(e,'Code',x);n.appendChild(e)
 joint.appendChild(n)
def fixed_param(name):
 n=d.createElement('RangeVariationParamValue');put(n,'Id',value(v[name],'Id'));put(n,'Type','FIXED');joint.appendChild(n)
range_param('Price',10,50,2);range_param('AdShare',0,1,.1);range_param('InvestmentShare',0,.5,.1)
fixed_param('InitialCapital');fixed_param('DebtLimit')
analysis=ch(joint,'AnalysisData');dataset_template=ch(analysis,'DataSet').cloneNode(True)
extra=['validAdShares','validInvestmentShares','validNetResults','validSubscribers','validQualities','validBudgets','validResiduals']
for name in extra:
 n=fresh(dataset_template.cloneNode(True));put(n,'Name',name);analysis.appendChild(n)
for n in analysis.getElementsByTagName('DataSet'):put(n,'SamplesToKeep',2000)
all_datasets=['validRuns','failedRuns']+extra
put(joint,'BeforeExperimentCode','\n'.join(name+'.reset();' for name in all_datasets))
put(joint,'AfterSimulationRunCode','''if (root.InputsOK > 0.5) {
  if (root.Operating > 0.5 && root.EquilibriumPassed > 0.5 && root.NetResult >= 0 && root.Profit > 0) {
    validRuns.add(root.Price, root.Profit);
    validAdShares.add(root.Price, root.AdShare);
    validInvestmentShares.add(root.Price, root.InvestmentShare);
    validNetResults.add(root.Price, root.NetResult);
    validSubscribers.add(root.Price, root.Subscribers);
    validQualities.add(root.Price, root.Quality);
    validBudgets.add(root.Price, root.DevelopmentBudget);
    validResiduals.add(root.Price, root.EquilibriumResidual);
  } else failedRuns.add(root.Price, root.Profit);
}''')
put(joint,'AfterExperimentCode','''int winner = -1;
for (int j = 0; j < validRuns.size(); j++) {
  if (winner == -1 || validRuns.getY(j) > validRuns.getY(winner)) winner = j;
}
String summaryLine = winner < 0 ? "Нет прибыльных сценариев с подтвержденным равновесием. Увеличьте горизонт или измените сетку." :
  String.format("Цена $%.2f; реклама %.2f%%; реинвестирование %.2f%%; прибыль $%,.0f/мес.",
    validRuns.getX(winner), 100 * validAdShares.getY(winner), 100 * validInvestmentShares.getY(winner), validRuns.getY(winner));
bestLabel.setText(summaryLine);
traceln(summaryLine);
if (winner >= 0) {
  double budget = validBudgets.getY(winner);
  double ad = validAdShares.getY(winner);
  traceln(String.format("Бюджет $%,.2f/мес.; реклама $%,.2f; качество $%,.2f; подписчики %,.2f; качество %.6f; невязка %.6f; результат за 480 мес. $%,.2f",
    budget, budget * ad, budget * (1 - ad), validSubscribers.getY(winner), validQualities.getY(winner), validResiduals.getY(winner), validNetResults.getY(winner)));
}''')
for n in joint.getElementsByTagName('Text'):
 if not has(n,'Name'):continue
 name=value(n,'Name')
 if name=='sweepHeader':put(n,'Text','Совместный подбор цены и распределения расходов: 1386 сценариев')
 if name=='sweepAxis':put(n,'Text','X: цена, $/мес.; Y: прибыль в равновесии, $/мес. Точки при одной цене имеют разные доли расходов.')
 if name=='bestLabel':put(n,'Text','После расчёта: лучшая цена, доля рекламы и доля реинвестирования среди допустимых сценариев.')
for i,n in enumerate(joint.getElementsByTagName('DatasetExpression')):put(n,'Title','Равновесие и окупаемость' if i==0 else 'Не прошли отбор')
put(ch(joint,'PresentationProperties'),'Title','Совместный подбор цены и расходов; равновесие за 480 месяцев')
# Extend single-run controls with two explicit decision shares.
sv=ch(sim,'Variables');sp=ch(sim,'Presentation');simvars={value(n,'Name'):n for n in sv.getElementsByTagName('Variable')}
controls={value(n,'Name'):n for n in sp.getElementsByTagName('Control')}
texts={value(n,'Name'):n for n in sp.getElementsByTagName('Text') if has(n,'Name')}
for name,default,y,label in [('adInput',.6,330,'Доля бюджета развития на рекламу (0–1):'),('investmentInput',.3,410,'Доля выручки на развитие (0–1):')]:
 n=fresh(simvars['priceInput'].cloneNode(True));put(n,'Name',name);put(ch(ch(n,'Properties'),'InitialValue'),'Code',default);sv.appendChild(n)
 control=fresh(next(iter(controls.values())).cloneNode(True));put(control,'Name',name+'EditBox');put(control,'Y',y);ep=ch(control,'ExtendedProperties');put(ep,'Link',name)
 if has(ep,'ActionCode'):put(ep,'ActionCode','')
 sp.appendChild(control)
 text=fresh(texts['pricePromptLabel'].cloneNode(True));put(text,'Name',name+'Label');put(text,'Y',y-25);put(text,'Text',label);sp.appendChild(text)
for n in sp.getElementsByTagName('Text'):
 if has(n,'Name') and value(n,'Name')=='priceHintLabel':put(n,'Text','Конечные числа: цена > 0; капитал ≥ 0; долг > 0; доли 0–1. Подтвердите каждое поле Enter.');put(n,'Y',470)
# All edit actions report validation without creating model events.
message='priceHintLabel.setText(!Double.isFinite(priceInput) || priceInput <= 0 || !Double.isFinite(capitalInput) || capitalInput < 0 || !Double.isFinite(limitInput) || limitInput <= 0 || !Double.isFinite(adInput) || adInput < 0 || adInput > 1 || !Double.isFinite(investmentInput) || investmentInput < 0 || investmentInput > 1 ? "Некорректные параметры. Исправьте ввод." : "Параметры приняты. Нажмите Run.");'
for control in sp.getElementsByTagName('Control'):put(ch(control,'ExtendedProperties'),'ActionCode',message)
params=ch(sim,'Parameters')
for name,expr in [('AdShare','adInput'),('InvestmentShare','investmentInput')]:
 n=d.createElement('Parameter');put(n,'ParameterName',name);e=d.createElement('ParameterValue');e.setAttribute('Class','CodeValue');put(e,'Code',expr);n.appendChild(e);params.appendChild(n)
# Run horizons and data windows.
for n in d.getElementsByTagName('ModelTimeProperties'):put(n,'FinalTime',480)
for n in d.getElementsByTagName('SamplesToKeep'):
 if ''.join(c.data for c in n.childNodes if c.nodeType in (c.TEXT_NODE,c.CDATA_SECTION_NODE))=='300':
  for c in list(n.childNodes):n.removeChild(c)
  n.appendChild(d.createTextNode('2000'))
# Keep original package for compatibility with the inherited project.
put(ch(d.documentElement,'Model'),'Name','SubscriptionPricingComplete')
put(ch(ch(sim,'PresentationProperties'),'Title') if False else ch(sim,'PresentationProperties'),'Title','SubscriptionPricingComplete — Simulation')
put(ch(d.documentElement,'Model'),'FixedTimeStep',0.01)
# Local refinement reproduces the second external grid.
fine=joint.cloneNode(True)
for e in fine.getElementsByTagName('Id'):
 if e.parentNode.tagName in ['RangeVariationParamValue','FreeformParamValue']:continue
 for c in list(e.childNodes):e.removeChild(c)
 e.appendChild(d.createCDATASection(new_id()))
put(fine,'Name','JointRefinement');put(fine,'NumberOfRuns',729)
settings={'Price':(32,36,.5),'AdShare':(.3,.5,.025),'InvestmentShare':(0,.2,.025)}
for n in fine.getElementsByTagName('RangeVariationParamValue'):
 name=next(k for k in settings if value(v[k],'Id')==value(n,'Id')) if value(n,'Type')=='RANGE' else None
 if name:
  for tag,x in zip(['From','To','Step'],settings[name]):put(ch(n,tag),'Code',x)
for n in fine.getElementsByTagName('Text'):
 if has(n,'Name') and value(n,'Name')=='sweepHeader':put(n,'Text','Уточнение цены и расходов вокруг результата базового перебора: 729 сценариев')
put(ch(fine,'PresentationProperties'),'Title','Уточнение: цена 32–36; реклама 30–50%; реинвестирование 0–20%')
experiments.appendChild(fine)
# A ready-to-run long-horizon check of the selected scenario.
check=fresh(sim.cloneNode(True));put(check,'Name','EquilibriumCheck');put(ch(check,'ModelTimeProperties'),'FinalTime',960)
put(ch(check,'PresentationProperties'),'Title','Проверка равновесия: $34; реклама 35%; реинвестирование 5%; 960 месяцев')
for n in ch(check,'Variables').getElementsByTagName('Variable'):
 name=value(n,'Name')
 if name in ['priceInput','adInput','investmentInput']:
  put(ch(ch(n,'Properties'),'InitialValue'),'Code',{'priceInput':34,'adInput':.35,'investmentInput':.05}[name])
for n in ch(check,'Presentation').getElementsByTagName('Text'):
 if has(n,'Name') and value(n,'Name')=='priceHintLabel':put(n,'Text','Готовый сценарий уточнённой сетки: цена 34; реклама 35%; реинвестирование 5%. Горизонт 960 мес.')
experiments.appendChild(check)
# Move link anchors together with their source variables; route market replacement above the population stocks.
by_id={value(n,'Id'):n for n in v.values()}
for link in deps.getElementsByTagName('Link'):
 source=by_id[link.getAttribute('SourceId')];put(link,'X',value(source,'X'));put(link,'Y',value(source,'Y'))
p=ch(v['MarketReplacement'],'Properties');pts=ch(p,'Points')
for n in list(pts.childNodes):pts.removeChild(n)
for x,y in [(0,0),(0,-160),(-1290,-160),(-1290,0)]:
 n=d.createElement('Point');put(n,'X',x);put(n,'Y',y);pts.appendChild(n)
# Save with original XML/CDATA structure intact.
out=BASE/'SubscriptionPricingComplete.alp';out.write_bytes(d.toxml(encoding='UTF-8'))
M.parse(str(out))
assert not d.getElementsByTagName('Event') and not d.getElementsByTagName('DynamicEvent')
assert 'firstPayback' not in out.read_text(encoding='utf-8')
print(out);print('variables',len(v),'information links',len(deps.getElementsByTagName('Link')),'events',len(d.getElementsByTagName('Event')))






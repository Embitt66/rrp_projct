import json, math
from pathlib import Path
from xml.dom import minidom as M
import verify_model as V
base=V.BASE
print(V.structural_checks())
d=M.parse(str(V.FILE))
experiments=d.getElementsByTagName('Experiments')[0]
for n in experiments.childNodes:
 if n.nodeType==n.ELEMENT_NODE:print(n.tagName,V.value(n,'Name'),V.value(V.ch(n,'ModelTimeProperties'),'FinalTime'))
# All object definitions have unique IDs. Parameter references may deliberately repeat IDs.
seen={}
for n in d.getElementsByTagName('Id'):
 if n.parentNode.tagName in ['RangeVariationParamValue','FreeformParamValue']:continue
 text=''.join(c.data for c in n.childNodes if c.nodeType in [c.TEXT_NODE,c.CDATA_SECTION_NODE])
 assert text not in seen,(text,seen.get(text),n.parentNode.tagName)
 seen[text]=n.parentNode.tagName
assert len(experiments.getElementsByTagName('ParamVariationExperiment'))==2
for experiment in experiments.getElementsByTagName('ParamVariationExperiment'):
 count=1
 for n in experiment.getElementsByTagName('RangeVariationParamValue'):
  assert V.value(n,'Id') in {V.value(n,'Id') for n in V.v.values()}
  if V.value(n,'Type')=='RANGE':
   get=lambda tag:float(V.value(V.ch(n,tag),'Code'))
   count*=round((get('To')-get('From'))/get('Step'))+1
 assert count==int(V.value(experiment,'NumberOfRuns'))
 print(V.value(experiment,'Name'),'grid combinations:',count)
# Confirm the final edited model still produces the independently checked steady solution.
r,_=V.run({'Price':34,'AdShare':.35,'InvestmentShare':.05},months=480,dt=.01)
assert r['EquilibriumPassed'][0]==1 and abs(r['Profit'][0]-1559677.3918936187)<.01
print('Final model spot check passed; equilibrium profit:',r['Profit'][0])
# Store standard JSON without nonstandard NaN values.
def clean(x):
 if isinstance(x,dict):return {k:clean(v) for k,v in x.items()}
 if isinstance(x,list):return [clean(v) for v in x]
 if isinstance(x,float) and not math.isfinite(x):return None
 return x
for name in ['verification_results.json','refinement_results.json']:
 p=base/name;data=clean(json.loads(p.read_text(encoding='utf-8')));p.write_text(json.dumps(data,ensure_ascii=False,indent=2,allow_nan=False),encoding='utf-8')
(base/'final_structure_check.json').write_text(json.dumps({'structure':V.structural_checks(),'unique_object_ids':len(seen),'experiments':['Simulation','JointSweep','JointRefinement','EquilibriumCheck'],'final_equilibrium_profit':float(r['Profit'][0]),'native_anylogic_build':'not available'},ensure_ascii=False,indent=2),encoding='utf-8')

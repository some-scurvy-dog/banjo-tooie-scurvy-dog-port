import importlib.util,re,tempfile,unittest
from pathlib import Path
APP=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('instrument',APP/'tools/instrument_continuous.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class Tests(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  found=[]
  for p in (APP/'generated').glob('*.c'):
   found+=re.findall(r'RECOMP_FUNC void gspropsDll_entrypoint_1\([^\n]*\n.*?^;}\n',p.read_text(),re.S|re.M)
  assert len(found)==1
  cls.body=re.sub(r'^    tooie_(?:continuous_poll|overlay_callsite_push|overlay_callsite_pop)\([^\n]*\n','',found[0],flags=re.M)
  cls.call='    tooie_observe_map_actor_list(rdram, ctx, 0x808001E0u);\n'
 def test_verification(self):
  before=self.body;self.assertEqual(m.verify_map_actor_list_source(self.body),1)
  self.assertEqual(self.body,before)
  final=self.body.replace('L_808001E0:\n','L_808001E0:\n    tooie_continuous_poll(rdram, ctx, 0x808001E0u);\n',1)
  m.verify_map_actor_list_hook(final)
  for changed in [self.body.replace(self.call,''),self.body.replace(self.call,self.call*2)]:
   with self.subTest(changed=changed),self.assertRaises(ValueError):m.verify_map_actor_list_source(changed)
  for changed in [final.replace('void gspropsDll_entrypoint_1(','void other('),
                  final+self.call.replace('tooie_observe_map_actor_list(','tooie_observe_map_actor_list ('),
                  final.replace('0x808001E0u);\n    //','0x808001E4u);\n    //'),
                  final.replace(self.call,'').replace('L_808001E0:\n',self.call+'L_808001E0:\n'),
                  final.replace(self.call,'').replace('    // 0x808001E0: blez        $s4, L_80800284\n',
                      '    // 0x808001E0: blez        $s4, L_80800284\n'+self.call),
                  final.replace('    tooie_continuous_poll(rdram, ctx, 0x808001E0u);\n','')]:
   with self.subTest(changed=changed),self.assertRaises(ValueError):m.verify_map_actor_list_hook(changed)
 def test_exact_function_body_fail_closed(self):
  for old,new in [('ctx->r20 = ctx->r5 | 0;','ctx->r20 = 1;'),('0x808001E0: blez','0x808001E0: bgtz'),('func_80108DC0(rdram, ctx);','other(rdram, ctx);'),('ctx->r4 = MEM_HU(ctx->r17, 0X8);','ctx->r4 = MEM_HU(ctx->r17, 0XA);')]:
   self.assertIn(old,self.body)
   with self.subTest(old=old),self.assertRaises(ValueError):m.verify_map_actor_list_source(self.body.replace(old,new))
  with self.assertRaises(ValueError):m.verify_map_actor_list_source(self.body+self.body)
 def test_scope(self):
  renamed=self.body.replace('void gspropsDll_entrypoint_1(','void other(').replace(self.call,'')
  self.assertEqual(m.verify_map_actor_list_source(renamed),0)
  m.verify_map_actor_list_hook(renamed)
 def test_instrument_counts(self):
  spec=importlib.util.spec_from_file_location('helper',APP/'tests/instrument_continuous_test.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
  for present in [False,True]:
   funcs=list(h.SECTIONS[0]['functions'])
   if present:funcs+=[dict(name='gspropsDll_entrypoint_1',vram=0x808000a0,size=0x204)]
   with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'fixture.c';p.write_text(h.PREREQUISITES+(self.body if present else ''))
    self.assertEqual(m.instrument(d,[{'functions':funcs}])['map_actor_list_observations'],int(present))
    if present:self.assertIn('tooie_continuous_poll(rdram, ctx, 0x808001E0u);\n    tooie_observe_map_actor_list',p.read_text())
if __name__=='__main__':unittest.main(verbosity=2)

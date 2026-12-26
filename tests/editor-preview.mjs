import assert from 'node:assert/strict';
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve, join } from 'node:path';
import { pathToFileURL } from 'node:url';
const [core, modulePath, dump] = process.argv.slice(2);
const tools = resolve(core, 'web', 'wasm');
const lib = name => import(pathToFileURL(join(tools, name)).href);
const { default: createFirmware } = await lib('firmware.mjs');
const { configure, connection } = await lib('test_protocol.mjs');
const id = 'solcast_24h', wasm = '/plugin-' + id + '.wasm';
const W = 1280, H = 800, dpi = 149;
// Synthetic layout and clock. No live data, credentials or physical device required.
const sets = [
  { day: 'today', chart: 'hourly', window: 'auto', band: true },
  { day: 'tomorrow', chart: 'hourly', window: 'fixed', start_hour: 6, end_hour: 20, band: false, bar_color: 'teal' },
  { day: 'today', chart: 'daily', days: 7, band: true, range_color: 'orange', radius: 4 }
];
const tiles = sets.map((opt,i) => ({ entity: 'plugin:' + id + '.forecast', name: 'PV forecast', state: 'ok', a: {},
  slot: [3,11,13][i], o: { size: 'square', plugin: { demo: false, ...opt } },
  x: { entities: { site: { attributes: { latitude: 48, longitude: 15 } } } }
}));
async function render(code) {
  const m = await createFirmware({ board: 'jc8012p4a1v3' });
  const read = key => m.ccall(key,'string',[],[]);
  const abi = read('preview_plugin_abi');
  const expected = JSON.parse(readFileSync(join(core,'web/src/wasm/renderer.json'),'utf8')).plugin_abi;
  assert.equal(abi, expected);
  console.log('Tessera WebAssembly ABI',abi);
  if (code) {
    m.FS.writeFile(wasm,code);
    await m.loadDynamicLibrary(wasm,{loadAsync:true,global:true,nodelete:true});
  }
  assert.equal(m._preview_init(W,H,dpi,5,5),1);
  if (code) assert.equal(m.ccall('preview_plugin','number',['string','string','string'],[wasm,id,'de']),1);
  m.ccall('preview_language','number',['string'],['de']);
  const epoch = Date.UTC(2026,10,15,12,0)/1000;
  let ms = 0;
  function tick(delta) {
    const end=ms+delta;
    while(ms<end) {
      ms+=40;
      m._preview_time(ms,epoch+Math.floor(ms/1000),3600);
      m._preview_render();
    }
  }
  tick(80);
  configure(connection(m),'PV',1,tiles);
  tick(2200);
  const cards = JSON.parse(read('preview_cards'));
  const layout = JSON.parse(read('preview_layout'));
  assert.equal(cards.length,3);
  const drawn = layout.objects.filter(o=>!o.hidden);
  for (const [i,card] of cards.entries()) {
    const visible = drawn.filter(o=>o.card===i);
    const labels = visible.filter(o=>o.type==='label' && o.text).map(o=>o.text);
    console.log('slot',card.slot,'plugin',card.plugin,card.w,card.h,labels.join(' | '));
    assert.equal(card.plugin,Boolean(code));
    if (!code) {
      assert.ok(labels.includes('ok'));
      assert.ok(labels.some(x=>/Plugin fehlt|Plugin missing/i.test(x)));
    } else {
      assert.ok(labels.includes(['DEMO PV heute','DEMO PV morgen','DEMO PV 7 Tage'][i]));
      assert.ok(labels.some(x=>/kWh/.test(x)));
      assert.ok(labels.every(x=>!/(Plugin fehlt|Plugin missing|^ok$|nicht erreichbar)/i.test(x)));
      // Count distinct bar positions with an actual fill and nonzero height.
      const bars = visible.filter(o=>o.type==='object' && o.bg != null && o.x2-o.x1>4 &&
        o.x2-o.x1 < card.w/4 && o.y2-o.y1>2);
      const positions = new Set(bars.map(o=>o.x1));
      assert.ok(positions.size>=6, 'expected a chart, not only labels');
      if(i===2) assert.equal(positions.size,7);
      if(i===1) assert.ok(!labels.some(x=>x.startsWith('P10-P90')));
    }
  }
  if(code) {
    for(let action=read('preview_next_action');action;action=read('preview_next_action')) {
      assert.doesNotMatch(action,/query_forecast_data|solcast_solar/, 'no Solcast calls in the editor');
    }
  }
  if (dump && (code || !modulePath)) {
    const ptr=m._preview_frame();
    writeFileSync(dump,Buffer.from(m.HEAPU8.buffer,ptr,W*H*4));
  }
}
await render(null);
if (modulePath) await render(readFileSync(modulePath));

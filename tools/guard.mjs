// Read-only inventory for the reference reviewer. Never import or execute reference code.
import {readFileSync, readdirSync} from 'node:fs';
import {join} from 'node:path';

const root = process.env.ARC_REFERENCE || String.raw`D:\Models\vibe_coding\CAS_Calculator`;
const structure = readdirSync(join(root, 'docs')).find(f => /^S?TRUCTURE\.md$/i.test(f));
if (!structure) throw Error('请提供含结构文档的主仓库只读副本');
const files = ['README.md', 'docs/DEVELOP.md', 'docs/'+structure, 'docs/PLUGINS.md',
  'arc/engine.py','arc/operations.py','arc/graph.py','arc/stat_table.py','web/catalog.js',
  'web/math/editor.js','web/math/convert.js','web/keypad.js','web/app-layout.js',
  'web/home.js','web/cas.js','web/graph.js','web/statistics/index.js',
  'tests/test_engine.py','tests/editor.test.js','tests/test_statistics.py','tests/browser.mjs'];
for (const name of files) {
  const source = readFileSync(join(root, name), 'utf8');
  if (!source.trim()) throw Error('空文件 '+name);
  const lines = source.split(/\r?\n/);
  const summary = lines.filter(s => /^(?:## |class |export (?:function|class|const) |def |    def test_)/.test(s));
  console.log(name, lines.length+' 行', summary.map(s => s.split(/[({=]/)[0].trim()).join(' · '));
}
console.log('只读清单完成。对照员须继续检查与变更有关的实现和测试，并给出差异、资源与验算清单。');

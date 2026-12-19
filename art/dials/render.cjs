// Standalone SVG plates already include the viewport and exact export scale.
const fs = require('node:fs');
const path = require('node:path');
const { Resvg } = require('@resvg/resvg-js');

const output = process.argv[2];
if (!output) throw new Error('Provide an output directory.');
const names = Array.from({length: 8}, (_, i) => 'face' + (i + 1));
for (const name of names.concat(['lunar', 'hours', 'minutes', 'seconds'])) {
    const source = fs.readFileSync(path.join(__dirname, name + '.svg'), 'utf8');
    // Keep these plates self-contained. All use elements point at local definitions.
    if (/<script|<image|href\s*=\s*['"][^#]/i.test(source)) throw new Error('Unexpected artwork in ' + name);
    const png = new Resvg(source, { font: { loadSystemFonts: false } }).render().asPng();
    fs.writeFileSync(path.join(output, name + '.png'), png);
}

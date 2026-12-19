// Static key pose, using the character and the approved instrument as independent scene objects.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const sharp = require('sharp');
const here = process.cwd();
const element=path.join(here, 'layers/A4-Greek-ink-layers.svg');
const dragon = fs.readFileSync(path.join(here, 'layers/dragon-open-palm.png'));
const orb = fs.readFileSync(element, 'utf8');
const parts = orb.slice(orb.indexOf('<defs>'), orb.lastIndexOf('</svg>'));
assert(orb.includes('viewBox="0 0 800 800"'));
assert(orb.includes('ΑΣΤΡΑ') && orb.includes('ΗΛΙΟΣ') && orb.includes('ΣΕΛΗΝΗ'));
assert.equal(dragon.readUInt32BE(16),1254);
assert.equal(dragon.readUInt32BE(20),1254);
const dragonURL='data:image/png;base64,'+dragon.toString('base64');
const canvas=1254, shift=[40,-8];
const configurations=[
  {x:964, y:402, side:170},
  {x:972, y:396, side:196},
  {x:981, y:388, side:222}
];
const selected=1;
function glimmer(x,y,w,h,opacity){
  return `<path opacity="${opacity}" transform="translate(${x} ${y}) scale(${w} ${h})" d="M 0 -1 C .105 -.24 .22 -.12 1 0 C .22 .12 .105 .24 0 1 C -.105 .24 -.22 .12 -1 0 C -.22 -.12 -.105 -.24 0 -1Z" fill="#fffaff" stroke="#ae7cf9" stroke-width=".095" stroke-linejoin="round"/>`;
}
function field(at){
  const y=at.y+at.side*.4531;
  const mid=(y+536)*.5;
  return `<g id="starlight" inkscape:groupmode="layer" inkscape:label="掌心星光">
    <defs>
      <radialGradient id="lilac">
        <stop stop-color="#f8eeff" stop-opacity=".85"/>
        <stop offset=".31" stop-color="#dfbcff" stop-opacity=".51"/>
        <stop offset=".62" stop-color="#b77aff" stop-opacity=".20"/>
        <stop offset="1" stop-color="#ab81fc" stop-opacity="0"/>
      </radialGradient>
      <radialGradient id="mist">
        <stop stop-color="#f4cbff" stop-opacity=".32"/>
        <stop offset=".44" stop-color="#d492ff" stop-opacity=".15"/>
        <stop offset="1" stop-color="#b076f9" stop-opacity="0"/>
      </radialGradient>
    </defs>
    <ellipse cx="962" cy="539" rx="74" ry="25" fill="url(#mist)"/>
    <ellipse cx="${at.x-6}" cy="${mid}" rx="39" ry="35" fill="url(#lilac)" opacity=".78"/>
    ${glimmer(at.x-6,mid,9.5,12,.98)}
    ${glimmer(at.x+17,mid+11,4.2,5.5,.9)}
    ${glimmer(at.x-26,mid-9,3,4,.83)}
  </g>`;
}
function scene(config, edge=canvas, bg=null, glow=true, optical=false, plate='layers/instrument-'){
  const px=config.x-config.side/2,py=config.y-config.side/2;
  const factor=edge/canvas;
  const pixelSide=Math.round(factor*config.side);
  const sx=optical?Math.round((px+shift[0])*factor)/factor-shift[0]:px;
  const sy=optical?Math.round((py+shift[1])*factor)/factor-shift[1]:py;
  const size=optical?pixelSide/factor:config.side;
  const model=optical?`<image x="0" y="0" width="800" height="800" xlink:href="data:image/png;base64,${fs.readFileSync(path.join(here,plate+pixelSide+'.png')).toString('base64')}"/>`:parts;
  return `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" width="${edge}" height="${edge}" viewBox="0 0 1254 1254">
<title>白龙娘 · 星海珠悬浮</title>
${bg?`<rect width="1254" height="1254" fill="${bg}"/>`:''}
<g id="pose" inkscape:groupmode="layer" inkscape:label="星海珠悬浮" transform="translate(${shift.join(' ')})">
  <g id="dragon" inkscape:groupmode="layer" inkscape:label="白龙娘 · 左臂展开">
    <image width="1254" height="1254" x="0" y="0" xlink:href="${dragonURL}"/>
  </g>
  ${glow?field(config):''}
  <g id="instrument" inkscape:groupmode="layer" inkscape:label="星海珠 · 希腊语铭文" transform="translate(${sx} ${sy}) scale(${size/800})">
  ${model}
  </g>
</g>
</svg>`;
}
async function exportPNG(svg, dest){
  return sharp(Buffer.from(svg), {unlimited:true}).png({compressionLevel:9}).toFile(path.resolve(here,dest));
}
async function run(){
 const conf=configurations[selected],doc=scene(conf);
 fs.writeFileSync(path.join(here,'Dragon-stellar-palm.svg'),doc);
 await exportPNG(scene(conf,canvas,null,true,true),'Dragon-stellar-palm.png');
 await exportPNG(scene(conf,820,null,true,true),'Dragon-stellar-palm-820.png');
 await exportPNG(scene(conf,960,'#312c47',true,true),'proof/dusk.png');
 await exportPNG(scene(conf,960,'#f5f2fb',true,true),'proof/dawn.png');
 await exportPNG(scene(conf,320,'#312c47',true,true),'proof/mini.png');
 console.log('Pose layout',conf,'origin',shift);
}
run().catch(err=>{console.error(err);process.exitCode=1});

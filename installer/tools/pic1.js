// Draws PIC1.PNG, the background XMB shows full screen while our
// program is selected: a tonal gamepad and, on the right, what the service does, with the marks
// of platforms, Telegram and Discord. The composition is the same as the tile background in the PS5
// tracker, at 1920×1080.
//
//   node installer/tools/pic1.js <server repository> <directory with Inter> <PIC1.PNG> [mockup.png]
//
// XMB puts its icons and labels on the left and center, and a clock in the top right,
// so everything readable sits at the bottom right, and under the interface only
// the dark background and the tonal figure remain. The mockup with an approximate XMB layout is needed
// to see this before the console.
const fs = require('fs');
const path = require('path');

const [server, fonts, out, mockOut] = process.argv.slice(2);
if (!server || !fonts || !out) {
  console.error('node pic1.js <server> <fonts> <PIC1.PNG> [mock.png]');
  process.exit(2);
}
const NM = path.join(server, 'brand/node_modules');
const { Resvg } = require(path.join(NM, '@resvg/resvg-js'));
const sharp = require(path.join(NM, 'sharp'));

const PUBLIC = path.join(server, 'src/public');
const FONTS = ['Inter-Regular.ttf', 'Inter-SemiBold.ttf'].map(f => path.join(fonts, f));
const MARK = fs.readFileSync(path.join(PUBLIC, 'brand/w-gamepad.svg'), 'utf8').match(/ d="([^"]+)"/)[1];

const W = 1920, H = 1080, BG = '#131c16', TEXT = '#f2f3f4';
const DESC = { y: 686, size: 32, weight: 600, text: 'Cross-platform game tracker' };
const PAD = { x: 860, y: 210, scale: 4.3, rotate: -10, fill: '#213425' };
const RIGHT = W - 168, MARK_H = 46, GAP = 38;
const ROWS = [
  { y: 734, marks: ['playstation-mark.svg', 'xbox-mark.svg', 'steam-mark.svg', 'nintendo-mark.svg'] },
  { y: 856, marks: ['telegram', 'discord.svg'] },
];

function markSvg(file) {
  if (file === 'telegram') {
    // Telegram has its own file, a blue disc; here a white disc with a cut-out plane.
    const t = fs.readFileSync(path.join(PUBLIC, 'services/telegram.svg'), 'utf8');
    const plane = t.match(/<path fill="#fff" d="([^"]+)"/)[1];
    return { vb: [0, 0, 24, 24], inner: `<mask id="tgm"><circle cx="12" cy="12" r="12" fill="#fff"/><path d="${plane}" fill="#000"/></mask><rect width="24" height="24" fill="#fff" mask="url(#tgm)"/>` };
  }
  const s = fs.readFileSync(path.join(PUBLIC, 'platforms', file), 'utf8');
  return { vb: s.match(/viewBox="([^"]+)"/)[1].split(/\s+/).map(Number), inner: s.replace(/^<svg[^>]*>/, '').replace(/<\/svg>\s*$/, '') };
}

function marks() {
  let svg = '';
  for (const row of ROWS) {
    const items = row.marks.map(markSvg).map(m => ({ ...m, w: MARK_H * m.vb[2] / m.vb[3] }));
    let x = RIGHT - items.reduce((a, m) => a + m.w, 0) - GAP * (items.length - 1);
    for (const m of items) {
      svg += `<svg x="${x}" y="${row.y}" width="${m.w}" height="${MARK_H}" viewBox="${m.vb.join(' ')}" fill="#fff">${m.inner}</svg>`;
      x += m.w + GAP;
    }
  }
  return `<g opacity="0.92">${svg}</g>`;
}

const render = svg => new Resvg(svg, { font: { fontFiles: FONTS, loadSystemFonts: false, defaultFontFamily: 'Inter' } }).render().asPng();

// An approximate XMB layout at 1080 lines: a row of categories, under the selected one a column
// of programs, the selected one larger and with a label, a clock in the corner.
function mock(icon) {
  const cats = Array.from({ length: 9 }, (_, i) => {
    const x = 142 + i * 172, on = i === 2;
    return `<rect x="${x - (on ? 52 : 38)}" y="${244 - (on ? 52 : 38)}" width="${on ? 104 : 76}" height="${on ? 104 : 76}" rx="16" fill="#fff" fill-opacity="${on ? 0.9 : 0.35}"/>`;
  }).join('');
  const others = [100, 668, 800, 932].map(y =>
    `<rect x="402" y="${y}" width="168" height="92" rx="6" fill="#fff" fill-opacity="0.28"/><rect x="640" y="${y + 30}" width="${260 + (y % 90)}" height="26" rx="6" fill="#fff" fill-opacity="0.28"/>`).join('');
  return `<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="${W}" height="${H}">
    ${cats}${others}
    <image x="326" y="392" width="320" height="176" xlink:href="data:image/png;base64,${icon}"/>
    <text x="668" y="478" font-family="Inter" font-size="44" fill="#fff">gowithme.club</text>
    <text x="668" y="528" font-family="Inter" font-size="30" fill="#fff" fill-opacity="0.75">12/04/2026 13:40</text>
    <text x="1752" y="92" text-anchor="end" font-family="Inter" font-size="34" fill="#fff" fill-opacity="0.85">12/4 13:40</text>
  </svg>`;
}

(async () => {
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect width="${W}" height="${H}" fill="${BG}"/>
    <path d="${MARK}" fill="${PAD.fill}" fill-rule="evenodd" transform="translate(${PAD.x} ${PAD.y}) rotate(${PAD.rotate} 160 100) scale(${PAD.scale})"/>
    ${marks()}
    <text x="${RIGHT}" y="${DESC.y}" text-anchor="end" font-family="Inter" font-weight="${DESC.weight}" font-size="${DESC.size}" fill="${TEXT}">${DESC.text}</text></svg>`;

  // The console needs a plain PNG: 24 bits, no alpha channel and no interlacing.
  const png = await sharp(render(svg)).removeAlpha().png({ compressionLevel: 9, progressive: false }).toBuffer();
  fs.writeFileSync(out, png);
  console.log(out, png.length, 'bytes');

  if (mockOut) {
    const icon = fs.readFileSync(path.join(path.dirname(out), 'ICON0.PNG')).toString('base64');
    await sharp(png).composite([{ input: Buffer.from(render(mock(icon))) }]).png().toFile(mockOut);
    console.log(mockOut);
  }
})();
